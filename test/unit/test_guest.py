"""Tests for the guest console helpers that do not need a simulator."""

import binascii
from pathlib import Path

import pytest

from guest import (
    SIMH_STARTUP,
    SIMH_VARIABLE,
    GuestError,
    bsd_sum,
    parse_sum,
    simh_binary,
    simh_environment,
    uu_encode_lines,
)

# Every byte value, long enough to span several uuencoded lines.
ALL_BYTES = bytes(range(256)) * 2


def test_bsd_sum_empty() -> None:
    assert bsd_sum(b"") == 0


def test_bsd_sum_known_value() -> None:
    # From `printf abc | sum -r`.
    assert bsd_sum(b"abc") == 16556


def test_parse_sum_single_file() -> None:
    assert parse_sum(b"# /usr/bin/sum /tmp/x; echo\r\n56151     6\r\n") == 56151


def test_parse_sum_keeps_leading_zero_value() -> None:
    assert parse_sum(b"08623  4641\n") == 8623


def test_parse_sum_missing() -> None:
    with pytest.raises(GuestError):
        parse_sum(b"sum: not found\n")


@pytest.mark.parametrize("size", [0, 1, 2, 3, 44, 45, 46])
def test_uu_round_trip_line_boundaries(size: int) -> None:
    decoded = b"".join(
        binascii.a2b_uu(line) for line in uu_encode_lines(ALL_BYTES[:size])
    )
    assert decoded == ALL_BYTES[:size]


def test_uu_encoded_lines_never_end_in_space() -> None:
    assert not any(line.endswith(b" ") for line in uu_encode_lines(bytes(450)))


def test_simh_binary_from_environment(monkeypatch: pytest.MonkeyPatch) -> None:
    monkeypatch.setenv(SIMH_VARIABLE, "/opt/simh/pdp11")
    assert simh_binary() == "/opt/simh/pdp11"


@pytest.mark.parametrize("value", [None, ""])
def test_simh_binary_unset(monkeypatch: pytest.MonkeyPatch, value: str | None) -> None:
    if value is None:
        monkeypatch.delenv(SIMH_VARIABLE, raising=False)
    else:
        monkeypatch.setenv(SIMH_VARIABLE, value)
    with pytest.raises(GuestError):
        simh_binary()


def test_simh_environment_empties_startup_file(tmp_path: Path) -> None:
    startup = tmp_path / SIMH_STARTUP
    startup.write_text("echo LEAKED\n")
    environment = simh_environment(str(tmp_path))
    assert environment["HOME"] == str(tmp_path)
    assert startup.read_text() == ""


def test_simh_environment_keeps_other_variables(
    monkeypatch: pytest.MonkeyPatch, tmp_path: Path
) -> None:
    monkeypatch.setenv(SIMH_VARIABLE, "/opt/simh/pdp11")
    assert simh_environment(str(tmp_path))[SIMH_VARIABLE] == "/opt/simh/pdp11"
