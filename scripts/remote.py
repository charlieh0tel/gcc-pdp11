"""Transfer files to and run programs on a running 2.11BSD machine.

Telnet and FTP only. This never boots, shuts down, or checks filesystems.
The account comes from the PDP11_USER environment variable, and the password
from PDP11_PASSWORD.

put HOST DIRECTORY FILE[=REMOTE_NAME]...
    Upload in binary mode, creating DIRECTORY if it does not exist.
get HOST DIRECTORY LOCAL_DIR NAME...
    Download in binary mode.
sh HOST DIRECTORY COMMAND...
    Run shell commands in DIRECTORY and print their output.
run HOST DIRECTORY EXPECTED_OUTPUT FILE...
    Check that each uploaded FILE has the same `sum` as the local copy, run it,
    and check that its last line is EXPECTED_OUTPUT and that it exits 0.
"""

import argparse
import ftplib
import os
import re
import socket
import sys
import time

from guest import GuestError, bsd_sum, parse_sum

IAC, DONT, DO, WONT, WILL = 255, 254, 253, 252, 251
ECHO, SUPPRESS_GO_AHEAD = 1, 3
# Telnet verbs that are followed by one option byte.
NEGOTIATION_VERBS = (DO, DONT, WILL, WONT)
# Options a normal telnet client lets the server enable.
ACCEPTED_SERVER_OPTIONS = (ECHO, SUPPRESS_GO_AHEAD)
TELNET_PORT = 23
# The quotes keep the end marker out of the echoed command line.
END_COMMAND = "; echo @@E''ND@@"
END_MARKER = rb"@@END@@\r?\n"
# The end of a shell prompt, such as "[pdp1183] % ", at the end of the output.
PROMPT = rb"[%$#] $"
# Environment variables that hold the account and its password.
USER_VARIABLE = "PDP11_USER"
PASSWORD_VARIABLE = "PDP11_PASSWORD"
# Seconds to let negotiation and terminal mode changes settle before typing.
SETTLE_SECONDS = 3
SHELL_START_SECONDS = 5
TYPING_SECONDS = 0.02
NETWORK_TIMEOUT_SECONDS = 60
COMMAND_TIMEOUT_SECONDS = 300
FTP_EXISTS_PREFIX = "550"


def negotiation_reply(verb: int, option: int) -> bytes:
    """Return the telnet reply to an option request, as a normal client would."""
    if verb == WILL and option in ACCEPTED_SERVER_OPTIONS:
        return bytes([IAC, DO, option])
    if verb == DO and option == SUPPRESS_GO_AHEAD:
        return bytes([IAC, WILL, option])
    return bytes([IAC, WONT if verb in (DO, DONT) else DONT, option])


def split_telnet(data: bytes) -> tuple[bytes, bytes]:
    """Split received bytes into (text, replies to send to the server)."""
    text = bytearray()
    replies = bytearray()
    i = 0
    while i < len(data):
        if data[i] == IAC and i + 2 < len(data) and data[i + 1] in NEGOTIATION_VERBS:
            replies += negotiation_reply(data[i + 1], data[i + 2])
            i += 3
        else:
            text.append(data[i])
            i += 1
    return bytes(text), bytes(replies)


def split_remote_name(item: str) -> tuple[str, str]:
    """Return (local path, remote name) from a FILE[=REMOTE_NAME] argument."""
    local, _, remote = item.partition("=")
    return local, remote or os.path.basename(local)


def last_output_line(output: bytes) -> str:
    """Return the last line a program printed, before the exit status line."""
    lines = output.replace(b"\r", b"").replace(b"\0", b"").decode("latin-1").split("\n")
    index = next((i for i, line in enumerate(lines) if line.startswith("exit=")), None)
    if index is None or index == 0:
        raise GuestError(f"no exit status in {output!r}")
    return lines[index - 1]


class MissingCredentials(Exception):
    """PDP11_USER or PDP11_PASSWORD is not set."""


def credentials(environment: dict[str, str] | None = None) -> tuple[str, str]:
    """Return (user, password) from the environment, or raise MissingCredentials."""
    if environment is None:
        environment = dict(os.environ)
    missing = [
        name for name in (USER_VARIABLE, PASSWORD_VARIABLE) if not environment.get(name)
    ]
    if missing:
        raise MissingCredentials(f"{' and '.join(missing)} not set")
    return environment[USER_VARIABLE], environment[PASSWORD_VARIABLE]


class SessionClosed(GuestError):
    """The machine closed the telnet connection."""


class Telnet:
    """A logged-in shell session; `pending` holds text not yet matched."""

    def __init__(self, host: str, user: str, password: str) -> None:
        self.sock = socket.create_connection((host, TELNET_PORT), timeout=10)
        self.sock.settimeout(1)
        self.pending = b""
        self.expect(rb"login: ")
        time.sleep(SETTLE_SECONDS)
        self._type(user)
        self.expect(rb"[Pp]assword:")
        time.sleep(1)
        self._type(password)
        # The shell flushes input when it starts, so wait until it prompts.
        self.expect(PROMPT, COMMAND_TIMEOUT_SECONDS)
        self.run("true")

    def expect(self, pattern: bytes, timeout: float = NETWORK_TIMEOUT_SECONDS) -> bytes:
        """Wait for a regex and return all text through the match."""
        deadline = time.monotonic() + timeout
        regex = re.compile(pattern)
        while True:
            match = regex.search(self.pending)
            if match:
                output = self.pending[: match.end()]
                self.pending = self.pending[match.end() :]
                return output
            if time.monotonic() > deadline:
                raise GuestError(f"no {pattern!r}; tail {self.pending[-300:]!r}")
            try:
                data = self.sock.recv(4096)
            except TimeoutError:
                continue
            if not data:
                raise SessionClosed(f"connection closed; tail {self.pending[-300:]!r}")
            text, replies = split_telnet(data)
            self.pending += text
            if replies:
                self.sock.sendall(replies)

    def send_keys(self, keys: bytes) -> None:
        """Type bytes one at a time, as a person at a terminal would."""
        for byte in keys:
            self.sock.sendall(bytes([byte]))
            time.sleep(TYPING_SECONDS)

    def _type(self, text: str) -> None:
        """Type a line, ending in CR LF."""
        self.send_keys(text.encode() + b"\r\n")

    def run(self, command: str, timeout: float = COMMAND_TIMEOUT_SECONDS) -> bytes:
        """Run a shell command and return its output after the echoed command."""
        self._type(command + END_COMMAND)
        output = self.expect(END_MARKER, timeout)
        # Drop the echoed command line and the marker that ends the output.
        body = output.split(b"\n", 1)[-1]
        return re.sub(END_MARKER + rb"$", b"", body)

    def replace_shell(self, path: str) -> None:
        """Exec another shell in this session and wait until it responds."""
        self._type(f"exec {path}")
        time.sleep(SHELL_START_SECONDS)
        self.run("true")

    def close(self) -> None:
        self._type("exit")
        time.sleep(1)
        self.sock.close()


def ftp_login(host: str, user: str, password: str) -> ftplib.FTP:
    ftp = ftplib.FTP(host, timeout=NETWORK_TIMEOUT_SECONDS)
    ftp.login(user, password)
    ftp.voidcmd("TYPE I")
    return ftp


def put(host: str, user: str, password: str, directory: str, items: list[str]) -> None:
    """Upload files to a directory, creating it if needed."""
    with ftp_login(host, user, password) as ftp:
        try:
            ftp.mkd(directory)
        except ftplib.error_perm as error:
            if not str(error).startswith(FTP_EXISTS_PREFIX):
                raise
            print(f"{host}: {directory} not created: {error}", file=sys.stderr)
        ftp.cwd(directory)
        for item in items:
            local, remote = split_remote_name(item)
            with open(local, "rb") as source:
                ftp.storbinary(f"STOR {remote}", source)
            print(f"{host}: put {directory}/{remote}")


def get(
    host: str,
    user: str,
    password: str,
    directory: str,
    local_dir: str,
    names: list[str],
) -> None:
    """Download files into a local directory."""
    os.makedirs(local_dir, exist_ok=True)
    with ftp_login(host, user, password) as ftp:
        ftp.cwd(directory)
        for name in names:
            with open(os.path.join(local_dir, name), "wb") as output:
                ftp.retrbinary(f"RETR {name}", output.write)
            print(f"{host}: got {directory}/{name}")


def shell(
    host: str, user: str, password: str, directory: str, commands: list[str]
) -> None:
    """Run commands in a directory and print their output."""
    session = Telnet(host, user, password)
    try:
        session.run(f"cd {directory}")
        for command in commands:
            output = session.run(command).replace(b"\r", b"").decode("latin-1")
            print(f"$ {command}\n{output}", flush=True)
    finally:
        session.close()


def run_files(
    host: str, user: str, password: str, directory: str, expected: str, paths: list[str]
) -> int:
    """Verify and run uploaded files; return how many of them failed."""
    failures = 0
    session = Telnet(host, user, password)
    try:
        session.run(f"cd {directory}")
        for path in paths:
            name = os.path.basename(path)
            with open(path, "rb") as source:
                local_sum = bsd_sum(source.read())
            remote_sum = parse_sum(session.run(f"/usr/bin/sum {name}"))
            if remote_sum != local_sum:
                raise GuestError(
                    f"{name}: sum {remote_sum} on {host}, {local_sum} here"
                )
            session.run(f"chmod 755 {name}")
            output = session.run(f"./{name} ; echo exit=$status")
            print(
                f"--- {host} {name}\n{output.replace(b'\r', b'').decode('latin-1')}",
                flush=True,
            )
            if last_output_line(output) != expected or b"exit=0" not in output:
                print(f"{host} {name}: FAILED", file=sys.stderr)
                failures += 1
    finally:
        session.close()
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    put_parser = commands.add_parser("put")
    put_parser.add_argument("host")
    put_parser.add_argument("directory")
    put_parser.add_argument("items", nargs="+")
    get_parser = commands.add_parser("get")
    get_parser.add_argument("host")
    get_parser.add_argument("directory")
    get_parser.add_argument("local_dir")
    get_parser.add_argument("names", nargs="+")
    sh_parser = commands.add_parser("sh")
    sh_parser.add_argument("host")
    sh_parser.add_argument("directory")
    sh_parser.add_argument("commands", nargs="+")
    run_parser = commands.add_parser("run")
    run_parser.add_argument("host")
    run_parser.add_argument("directory")
    run_parser.add_argument("expected")
    run_parser.add_argument("files", nargs="+")
    args = parser.parse_args()

    try:
        user, password = credentials()
    except MissingCredentials as error:
        print(f"remote.py: {error}", file=sys.stderr)
        return 2

    try:
        if args.command == "put":
            put(args.host, user, password, args.directory, args.items)
        elif args.command == "get":
            get(args.host, user, password, args.directory, args.local_dir, args.names)
        elif args.command == "sh":
            shell(args.host, user, password, args.directory, args.commands)
        else:
            failures = run_files(
                args.host, user, password, args.directory, args.expected, args.files
            )
            return 1 if failures else 0
    except (GuestError, OSError, ftplib.Error) as error:
        print(f"remote.py: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
