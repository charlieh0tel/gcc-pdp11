"""Tests for the test server helpers that do not need a machine."""

from testserver import split_program_output


def test_splits_output_and_status() -> None:
    assert split_program_output(b"hello\nexit=0\n") == (b"hello\n", 0)


def test_no_output() -> None:
    assert split_program_output(b"exit=134\n") == (b"", 134)


def test_uses_last_status_when_program_prints_one() -> None:
    assert split_program_output(b"exit=5\nmore\nexit=1\n") == (b"exit=5\nmore\n", 1)


def test_accepts_carriage_returns() -> None:
    assert split_program_output(b"exit=1\r\n") == (b"", 1)


def test_missing_status() -> None:
    assert split_program_output(b"Segmentation fault\n") == (
        b"Segmentation fault\n",
        None,
    )
