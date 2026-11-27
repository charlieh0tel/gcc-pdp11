"""Tests for the guest console helpers that do not need a simulator."""

import pytest

from guest import GuestError, bsd_sum, parse_sum, uu_decode_block, uu_encode_lines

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


def test_uu_round_trip_through_console_noise() -> None:
    body = b"\r\n".join(uu_encode_lines(ALL_BYTES))
    text = b"# uuencode\r\nbegin 644 x\r\n" + body + b"\r\nend\r\n# "
    assert uu_decode_block(text) == ALL_BYTES


@pytest.mark.parametrize("size", [0, 1, 2, 3, 44, 45, 46])
def test_uu_round_trip_line_boundaries(size: int) -> None:
    body = b"\n".join(uu_encode_lines(ALL_BYTES[:size]))
    assert uu_decode_block(b"begin 644 x\n" + body + b"\nend\n") == ALL_BYTES[:size]


def test_uu_encoded_lines_never_end_in_space() -> None:
    assert not any(line.endswith(b" ") for line in uu_encode_lines(bytes(450)))


def test_uu_decode_rejects_truncated_block() -> None:
    with pytest.raises(GuestError):
        uu_decode_block(b"begin 644 x\n#86)C\n")
