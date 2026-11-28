"""Run test programs on a 2.11BSD SIMH guest for a DejaGnu board.

The Debian simh 3.8.1 build aborts when attaching Ethernet, and the console takes
about 1000 characters per second. So the host writes each program into the file
behind a second disk, and the guest copies it from the raw device with dd. Clients
use `testserver.py exec`, as for a real machine.

serve IMAGE_DIR SOCKET
    Boot the simulator in IMAGE_DIR and serve until killed. A program that does
    not finish costs a reboot, and IMAGE_DIR must be a scratch copy. The simulator
    config attaches TRANSFER_DISK as the second drive. Its first two blocks are a
    copy of the system disk's boot block and label, without which the driver
    refuses the drive.
"""

import argparse
import os
import signal
import sys

from guest import END_COMMAND, END_MARKER, Console, GuestError, bsd_sum, parse_sum
from testserver import (
    REMOTE_PREFIX,
    RUN_TIMEOUT_SECONDS,
    TIMEOUT_STATUS,
    TRANSFER_STATUS,
    serve,
    split_program_output,
    stop_on_signal,
)

REMOTE_DIRECTORY = "/tmp"
COMMAND_TIMEOUT_SECONDS = 60
TRANSFER_DISK = "transfer.dsk"
TRANSFER_DEVICE = "/dev/rxp1a"
BLOCK_BYTES = 512
LABEL_BLOCKS = 2
# Each program goes to the next slot on the transfer disk. SIMH reads the disk
# through stdio, which could return stale data if a read landed in the region of
# the previous one.
SLOT_BLOCKS = 128
SLOT_COUNT = 64


def strip_echoed_command(output: bytes) -> bytes:
    """Return console output without the echoed first line."""
    return output.partition(b"\n")[2]


class SimhMachine:
    """A booted simulator whose shell is in REMOTE_DIRECTORY."""

    def __init__(self, image_dir: str) -> None:
        self.image_dir = image_dir
        self.serial = 0
        self.console: Console
        self._start()

    def _start(self) -> None:
        self.console = Console(self.image_dir)
        self.console.boot()
        self._command(f"cd {REMOTE_DIRECTORY}")

    def stop(self) -> None:
        """Kill the simulator."""
        self.console.kill()

    def _command(self, command: str, timeout: float = COMMAND_TIMEOUT_SECONDS) -> bytes:
        """Run a shell command and return its output, without the command."""
        os.write(self.console.master, command.encode() + END_COMMAND)
        output = self.console.expect(END_MARKER, timeout).replace(b"\r", b"")
        return strip_echoed_command(output)

    def upload(self, path: str) -> None:
        """Copy a file to the guest and check it against the guest's sum."""
        self.serial += 1
        name = self._remote_name()
        with open(path, "rb") as source:
            data = source.read()
        blocks, remainder = divmod(len(data), BLOCK_BYTES)
        if remainder:
            blocks += 1
            data = data.ljust(blocks * BLOCK_BYTES, b"\0")
        if blocks > SLOT_BLOCKS:
            raise GuestError(f"{path}: {blocks} blocks does not fit a slot")
        skip = LABEL_BLOCKS + self.serial % SLOT_COUNT * SLOT_BLOCKS
        with open(os.path.join(self.image_dir, TRANSFER_DISK), "r+b") as disk:
            disk.seek(skip * BLOCK_BYTES)
            disk.write(data)
        self._command(
            f"/bin/dd if={TRANSFER_DEVICE} of={name} bs={BLOCK_BYTES} "
            f"skip={skip} count={blocks} 2>/dev/null"
        )
        guest_sum = parse_sum(self._command(f"/usr/bin/sum {name}"))
        if guest_sum != bsd_sum(data):
            raise GuestError(f"{name}: sum mismatch: guest {guest_sum}")

    def run(self) -> tuple[bytes, int]:
        """Run the uploaded program and return its output and exit status."""
        name = self._remote_name()
        command = f"chmod 755 {name} ; ./{name} ; echo exit=$? ; rm -f {name} core"
        try:
            raw = self._command(command, RUN_TIMEOUT_SECONDS)
        except GuestError as error:
            print(f"simhserver: {name}: {error}", file=sys.stderr)
            self.stop()
            self._start()
            return b"", TIMEOUT_STATUS
        output, status = split_program_output(raw)
        return output, TRANSFER_STATUS if status is None else status

    def _remote_name(self) -> str:
        return f"{REMOTE_PREFIX}{self.serial}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    serve_parser = commands.add_parser("serve")
    serve_parser.add_argument("image_dir")
    serve_parser.add_argument("socket")
    args = parser.parse_args()

    signal.signal(signal.SIGTERM, stop_on_signal)
    machine = SimhMachine(args.image_dir)
    try:
        serve(machine, args.socket)
    finally:
        machine.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
