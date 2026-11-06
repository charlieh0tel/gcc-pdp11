"""Tests for the SIMH test server that do not need a simulator."""

from pathlib import Path

import pytest

from guest import GuestError, bsd_sum
from simhserver import (
    BLOCK_BYTES,
    LABEL_BLOCKS,
    SLOT_BLOCKS,
    SLOT_COUNT,
    TRANSFER_DISK,
    SimhMachine,
    strip_echoed_command,
)
from testserver import TIMEOUT_STATUS, TRANSFER_STATUS

DISK_BLOCKS = LABEL_BLOCKS + SLOT_COUNT * SLOT_BLOCKS


class FakeConsole:
    """Records whether the simulator was killed."""

    def __init__(self) -> None:
        self.killed = False

    def kill(self) -> None:
        self.killed = True


class ScriptedMachine(SimhMachine):
    """A machine with no simulator, whose commands get queued replies."""

    def __init__(self, image_dir: str) -> None:
        self.commands: list[str] = []
        # Output of each command in turn; an exception is raised instead.
        self.replies: list[bytes | GuestError] = []
        self.consoles: list[FakeConsole] = []
        super().__init__(image_dir)

    def _start(self) -> None:
        self.consoles.append(FakeConsole())

    def _command(self, command: str, timeout: float = 0) -> bytes:
        self.commands.append(command)
        reply = self.replies.pop(0)
        if isinstance(reply, GuestError):
            raise reply
        return reply


@pytest.fixture
def machine(tmp_path: Path) -> ScriptedMachine:
    (tmp_path / TRANSFER_DISK).write_bytes(bytes(DISK_BLOCKS * BLOCK_BYTES))
    result = ScriptedMachine(str(tmp_path))
    result.console = result.consoles[0]  # type: ignore[assignment]
    return result


def upload(machine: ScriptedMachine, tmp_path: Path, data: bytes) -> bytes:
    """Upload data with a guest that reports the sum of the padded file."""
    source = tmp_path / "program"
    source.write_bytes(data)
    padded = data.ljust(-(-len(data) // BLOCK_BYTES) * BLOCK_BYTES, b"\0")
    machine.replies = [b"", f"{bsd_sum(padded)} 1\n".encode()]
    machine.upload(str(source))
    return padded


def test_strip_echoed_command() -> None:
    assert strip_echoed_command(b"ls\nfile\n") == b"file\n"


def test_upload_writes_padded_program_to_slot(
    machine: ScriptedMachine, tmp_path: Path
) -> None:
    padded = upload(machine, tmp_path, b"\x01" * (BLOCK_BYTES + 1))
    skip = LABEL_BLOCKS + SLOT_BLOCKS
    disk = (tmp_path / TRANSFER_DISK).read_bytes()
    start = skip * BLOCK_BYTES
    assert disk[start : start + len(padded)] == padded
    assert f"skip={skip} count=2 " in machine.commands[0]
    assert machine.commands[1] == "/usr/bin/sum t1"


def test_upload_wraps_slots_clear_of_label(
    machine: ScriptedMachine, tmp_path: Path
) -> None:
    machine.serial = SLOT_COUNT - 1
    upload(machine, tmp_path, b"\x01" * BLOCK_BYTES)
    assert f"skip={LABEL_BLOCKS} " in machine.commands[0]
    disk = (tmp_path / TRANSFER_DISK).read_bytes()
    assert disk[: LABEL_BLOCKS * BLOCK_BYTES] == bytes(LABEL_BLOCKS * BLOCK_BYTES)


def test_upload_rejects_sum_mismatch(machine: ScriptedMachine, tmp_path: Path) -> None:
    source = tmp_path / "program"
    source.write_bytes(b"\x01" * BLOCK_BYTES)
    machine.replies = [b"", f"{bsd_sum(source.read_bytes()) + 1} 1\n".encode()]
    with pytest.raises(GuestError, match="sum mismatch"):
        machine.upload(str(source))


def test_upload_rejects_program_larger_than_slot(
    machine: ScriptedMachine, tmp_path: Path
) -> None:
    source = tmp_path / "program"
    source.write_bytes(bytes(SLOT_BLOCKS * BLOCK_BYTES + 1))
    with pytest.raises(GuestError, match="does not fit"):
        machine.upload(str(source))
    assert machine.commands == []


def test_run_returns_output_and_status(machine: ScriptedMachine) -> None:
    machine.replies = [b"hello\nexit=3\n"]
    assert machine.run() == (b"hello\n", 3)


def test_run_without_status_is_transfer_failure(machine: ScriptedMachine) -> None:
    machine.replies = [b"not found\n"]
    assert machine.run() == (b"not found\n", TRANSFER_STATUS)


def test_run_timeout_kills_and_restarts(machine: ScriptedMachine) -> None:
    machine.replies = [GuestError("no marker")]
    old_console = machine.consoles[0]
    assert machine.run() == (b"", TIMEOUT_STATUS)
    assert old_console.killed
    assert len(machine.consoles) == 2
