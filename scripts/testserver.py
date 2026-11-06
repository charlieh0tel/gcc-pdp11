"""Run test programs on a real 2.11BSD machine for a DejaGnu board.

Logging in takes several seconds, so a server holds one FTP and one telnet
session open, and each test asks it to upload and run one binary.

serve HOST DIRECTORY SOCKET
    Serve until killed. DIRECTORY is created in the account's home if needed.
    The password comes from PDP11_PASSWORD, the account from PDP11_USER.
exec SOCKET FILE
    Run FILE through the server. Prints its output and then a line exit=N. N is
    TIMEOUT_STATUS if it did not finish, and TRANSFER_STATUS if it did not run.
"""

import argparse
import ftplib
import os
import re
import signal
import socket
import sys
import time
import types
from typing import Protocol

from guest import GuestError
from remote import DEFAULT_USER, SessionClosed, Telnet, ftp_login

# Each test program gets its own file on the machine, named with this prefix and
# a serial number, so that no test overwrites a file that was just executed.
REMOTE_PREFIX = "t"
# Some tests legitimately take several minutes, such as 920501-6 at about three.
RUN_TIMEOUT_SECONDS = 600
RECOVER_TIMEOUT_SECONDS = 60
REQUEST_BYTES = 4096
INTERRUPT = b"\x03"
# Exit statuses that a program cannot report through tcsh's $status.
TIMEOUT_STATUS = 998
TRANSFER_STATUS = 999
EXIT_LINE = rb"exit=(\d+)\r?\n"


def split_program_output(output: bytes) -> tuple[bytes, int | None]:
    """Return (output before the exit status line, status), or None if absent."""
    matches = list(re.finditer(EXIT_LINE, output))
    if not matches:
        return output, None
    last = matches[-1]
    return output[: last.start()], int(last.group(1))


class ProgramRunner(Protocol):
    """A machine that takes one program at a time."""

    def upload(self, path: str) -> None: ...

    def run(self) -> tuple[bytes, int]: ...


class Machine:
    """Open FTP and telnet sessions in the test directory on one machine."""

    def __init__(self, host: str, user: str, password: str, directory: str) -> None:
        self.host = host
        self.user = user
        self.password = password
        self.directory = directory
        self.ftp: ftplib.FTP | None = None
        self.shell: Telnet | None = None
        self.serial = 0

    def _connect_ftp(self) -> ftplib.FTP:
        ftp = ftp_login(self.host, self.user, self.password)
        try:
            ftp.mkd(self.directory)
        except ftplib.error_perm as error:
            print(f"testserver: {self.directory}: {error}", file=sys.stderr)
        ftp.cwd(self.directory)
        return ftp

    def _connect_shell(self) -> Telnet:
        shell = Telnet(self.host, self.user, self.password)
        shell.run(f"cd {self.directory}")
        shell.run("limit coredumpsize 0")
        # tcsh exits after about 300 commands in one session, so run tests from
        # the Bourne shell. The core size limit carries over.
        shell.replace_shell("/bin/sh")
        return shell

    def upload(self, path: str) -> None:
        """Upload a file, reconnecting once if the session has gone away."""
        self.serial += 1
        for attempt in (1, 2):
            try:
                if self.ftp is None:
                    self.ftp = self._connect_ftp()
                with open(path, "rb") as source:
                    self.ftp.storbinary(f"STOR {self._remote_name()}", source)
                return
            except (OSError, EOFError, ftplib.Error) as error:
                print(f"testserver: upload {attempt}: {error}", file=sys.stderr)
                self.ftp = None
                if attempt == 2:
                    raise

    def run(self) -> tuple[bytes, int]:
        """Run the uploaded program and return its output and exit status."""
        name = self._remote_name()
        if self.shell is None:
            self.shell = self._connect_shell()
        command = f"chmod 755 {name} ; ./{name} ; echo exit=$? ; rm -f {name}"
        try:
            try:
                raw = self.shell.run(command, RUN_TIMEOUT_SECONDS)
            except SessionClosed as error:
                # Not the test's fault, so run it once more in a new session.
                print(f"testserver: {name}: rerun: {error}", file=sys.stderr)
                self.shell = self._connect_shell()
                raw = self.shell.run(command, RUN_TIMEOUT_SECONDS)
        except GuestError as error:
            print(f"testserver: {name}: {error}", file=sys.stderr)
            self._interrupt(name)
            return b"", TIMEOUT_STATUS
        output, status = split_program_output(raw.replace(b"\r", b""))
        return output, TRANSFER_STATUS if status is None else status

    def _remote_name(self) -> str:
        return f"{REMOTE_PREFIX}{self.serial}"

    def _interrupt(self, name: str) -> None:
        """Stop a program that overran, or start a new session if that fails."""
        assert self.shell is not None
        try:
            self.shell.sock.sendall(INTERRUPT)
            time.sleep(1)
            self.shell.run(f"rm -f {name}", RECOVER_TIMEOUT_SECONDS)
        except (GuestError, OSError) as error:
            print(f"testserver: new session: {error}", file=sys.stderr)
            self.shell = None


def serve(machine: ProgramRunner, socket_path: str) -> None:
    """Handle one request at a time, because the machine runs one test at a time."""
    if os.path.exists(socket_path):
        os.unlink(socket_path)
    with socket.socket(socket.AF_UNIX) as server:
        server.bind(socket_path)
        server.listen(1)
        while True:
            connection, _ = server.accept()
            with connection:
                path = connection.recv(REQUEST_BYTES).decode()
                try:
                    machine.upload(path)
                    output, status = machine.run()
                except (OSError, EOFError, ftplib.Error, GuestError) as error:
                    output = f"testserver: {error}\n".encode()
                    status = TRANSFER_STATUS
                connection.sendall(output + f"exit={status}\n".encode())


def run_through_server(socket_path: str, path: str) -> None:
    """Send one request and print the result."""
    with socket.socket(socket.AF_UNIX) as client:
        client.connect(socket_path)
        client.sendall(os.path.abspath(path).encode())
        while data := client.recv(REQUEST_BYTES):
            sys.stdout.buffer.write(data)


def stop_on_signal(_signal_number: int, _frame: types.FrameType | None) -> None:
    sys.exit(0)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    serve_parser = commands.add_parser("serve")
    serve_parser.add_argument("host")
    serve_parser.add_argument("directory")
    serve_parser.add_argument("socket")
    exec_parser = commands.add_parser("exec")
    exec_parser.add_argument("socket")
    exec_parser.add_argument("file")
    args = parser.parse_args()

    if args.command == "exec":
        run_through_server(args.socket, args.file)
        return 0

    password = os.environ.get("PDP11_PASSWORD")
    if password is None:
        print("testserver: PDP11_PASSWORD is not set", file=sys.stderr)
        return 2
    signal.signal(signal.SIGTERM, stop_on_signal)
    user = os.environ.get("PDP11_USER", DEFAULT_USER)
    serve(Machine(args.host, user, password, args.directory), args.socket)
    return 0


if __name__ == "__main__":
    sys.exit(main())
