"""Run programs on a 2.11BSD SIMH guest, uploaded over its console.

The simulator is the Open SIMH pdp11 named by the PDP11_SIMH environment
variable, which build.sh sets.

run IMAGE_DIR EXPECTED_OUTPUT FILE...
    Upload each file, check it against guest `sum`, run it, and check that it
    prints EXPECTED_OUTPUT and exits 0.
"""

import argparse
import binascii
import os
import pty
import re
import select
import signal
import subprocess
import sys
import time

END_MARKER = rb"@@END@@\r?\n"
# The quotes keep the end marker out of the echoed command line.
END_COMMAND = b"; echo @@E''ND@@\r"
SHELL_PROMPT = rb"# $"
BOOT_PROMPT = rb":\s*$"
# Bytes of file data in each uuencoded line, the conventional maximum.
UU_LINE_BYTES = 45
SIMH_CONFIG = "scratch.ini"
# Open SIMH runs $HOME/simh.ini at startup, or ./simh.ini if that is absent,
# before the config named on its command line.
SIMH_STARTUP = "simh.ini"
SIMH_VARIABLE = "PDP11_SIMH"
# fsck needs a scratch file to check a large /usr.
FSCK_SCRATCH = "/tmp/fsck.scr"
SUM_MODULUS = 0x10000


class GuestError(Exception):
    """The guest did something other than what was expected."""


def bsd_sum(data: bytes) -> int:
    """Return the BSD 16-bit rotating checksum printed by the guest's `sum`."""
    checksum = 0
    for byte in data:
        checksum = (checksum >> 1) + ((checksum & 1) << 15) + byte
        checksum %= SUM_MODULUS
    return checksum


def parse_sum(output: bytes) -> int:
    """Return the checksum from the output of `sum` on a single file."""
    match = re.search(rb"^(\d+)\s+\d+\s*$", output.replace(b"\r", b""), re.MULTILINE)
    if match is None:
        raise GuestError(f"no sum in {output!r}")
    return int(match.group(1))


def uu_encode_lines(data: bytes) -> list[bytes]:
    """Return uuencoded body lines, using backticks so no line ends in a space."""
    lines = [
        binascii.b2a_uu(data[i : i + UU_LINE_BYTES], backtick=True).rstrip(b"\n")
        for i in range(0, len(data), UU_LINE_BYTES)
    ]
    lines.append(b"`")
    return lines


def simh_binary() -> str:
    """Return the simulator path from PDP11_SIMH."""
    path = os.environ.get(SIMH_VARIABLE)
    if not path:
        raise GuestError(f"{SIMH_VARIABLE} is not set")
    return path


def simh_environment(image_dir: str) -> dict[str, str]:
    """Write an empty startup file in image_dir and return an environment with
    HOME there, so Open SIMH runs no startup file but that one."""
    with open(os.path.join(image_dir, SIMH_STARTUP), "w"):
        pass
    return {**os.environ, "HOME": image_dir}


class Console:
    """A running simulator; `pending` holds output not yet matched by expect."""

    def __init__(self, image_dir: str) -> None:
        simh = simh_binary()
        self.master, slave = pty.openpty()
        self.process = subprocess.Popen(
            [simh, SIMH_CONFIG],
            cwd=image_dir,
            env=simh_environment(image_dir),
            stdin=slave,
            stdout=slave,
            stderr=slave,
            close_fds=True,
            start_new_session=True,
        )
        os.close(slave)
        self.pending = b""

    def _read(self, timeout: float) -> None:
        ready, _, _ = select.select([self.master], [], [], timeout)
        if ready:
            self.pending += os.read(self.master, 65536)

    def expect(self, pattern: bytes, timeout: float = 120) -> bytes:
        """Wait for a regex and return all output through the match."""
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
            self._read(0.2)

    def send(self, data: bytes, pace: float = 0.003) -> None:
        """Send one byte at a time, draining output so neither side stalls."""
        for i in range(len(data)):
            os.write(self.master, data[i : i + 1])
            self._read(pace)

    def run(self, command: str, timeout: float = 300) -> bytes:
        """Run a shell command, log its output, and return it."""
        self.send(command.encode() + END_COMMAND)
        output = self.expect(END_MARKER, timeout)
        text = output.replace(b"\r", b"").decode("latin-1")
        print(text if len(text) < 2000 else f"{command}: {len(text)} bytes", flush=True)
        return output

    def boot(self) -> None:
        """Boot to the single-user shell, check filesystems, and mount /usr."""
        self.expect(BOOT_PROMPT, 60)
        self.send(b"\r")
        self.expect(SHELL_PROMPT)
        self.run(f"fsck -p -t {FSCK_SCRATCH}", 600)
        self.run("mount /usr")

    def shutdown(self) -> None:
        """Flush the filesystems and exit the simulator cleanly."""
        self.run("cd /; umount /usr")
        self.run("sync")
        self.run("sync")
        # SIGINT is what the WRU character raises on a controlling terminal.
        self.process.send_signal(signal.SIGINT)
        self.expect(rb"sim> ", 15)
        os.write(self.master, b"quit\r")
        self.process.wait(timeout=15)

    def kill(self) -> None:
        """Kill this simulator instance if it is still running."""
        if self.process.poll() is None:
            self.process.kill()
            self.process.wait(timeout=15)


def upload_and_run(console: Console, path: str, expected_output: str) -> bool:
    """Upload a binary, verify it, run it, and return whether it did as expected."""
    name = os.path.basename(path)
    with open(path, "rb") as source:
        data = source.read()
    console.send(b"cd /tmp; /usr/bin/uudecode\r")
    time.sleep(0.5)
    console.send(f"begin 755 {name}\r".encode())
    for line in uu_encode_lines(data):
        console.send(line + b"\r", pace=0.001)
    console.send(b"end\r")
    console.run("cd /")
    guest_sum = parse_sum(console.run(f"/usr/bin/sum /tmp/{name}"))
    if guest_sum != bsd_sum(data):
        raise GuestError(f"{name}: sum mismatch: guest {guest_sum}")
    output = console.run(f"/tmp/{name}; echo exit=$?").replace(b"\r", b"")
    console.run(f"rm -f /tmp/{name}")
    wanted = f"\n{expected_output}\nexit=0\n".encode()
    if wanted not in output:
        print(f"guest.py: {name}: unexpected output", file=sys.stderr)
        return False
    return True


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    run_parser = commands.add_parser("run")
    run_parser.add_argument("image_dir")
    run_parser.add_argument("expected_output")
    run_parser.add_argument("files", nargs="+")
    args = parser.parse_args()

    console = Console(args.image_dir)
    failures = 0
    try:
        console.boot()
        for path in args.files:
            if not upload_and_run(console, path, args.expected_output):
                failures += 1
        console.shutdown()
    except GuestError as error:
        print(f"guest.py: {error}", file=sys.stderr)
        return 1
    finally:
        console.kill()
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
