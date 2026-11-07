"""Tests for the kilo session helpers that do not need a machine."""

from itertools import islice

from kilotest import cursor_replies, normalize_text, without_echo
from remote import END_COMMAND


def test_replies_alternate_start_and_corner() -> None:
    assert list(islice(cursor_replies(), 3)) == [
        b"\x1b[1;1R",
        b"\x1b[24;80R",
        b"\x1b[1;1R",
    ]


def test_normalize_drops_carriage_returns_and_nulls() -> None:
    assert normalize_text(b"a\r\nb\r\0\n") == b"a\nb\n"


def test_normalize_keeps_plain_text() -> None:
    assert normalize_text(b"int x;\n") == b"int x;\n"


def test_without_echo_keeps_plain_output() -> None:
    assert without_echo(b"new tty\r\n") == b"new tty\r\n"


def test_without_echo_drops_late_echo() -> None:
    echoed = b"[host] % stty" + END_COMMAND.encode() + b"\r\0\r\nnew tty\r\n"
    assert without_echo(echoed) == b"new tty\r\n"
