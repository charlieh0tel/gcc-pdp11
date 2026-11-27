"""Tests for the interactive oksh session data that do not need a machine."""

import re

from dashtest import reply_to
from okshtest import FIRST_JOB, OKSH_PROMPT, SECOND_JOB, STEPS, output_line


def test_prompt_matches_host_prompt_at_end_of_output() -> None:
    assert re.search(OKSH_PROMPT, b"abc\r\npdp1183$ ")


def test_prompt_ignores_dollar_within_a_line() -> None:
    assert not re.search(OKSH_PROMPT, b"cost $5\r\n")


def test_each_step_expects_output() -> None:
    assert all(keys and end and expected for keys, end, expected in STEPS)


def test_output_line_is_not_in_the_redrawn_input() -> None:
    echo = b"echo bc\x08\x08abc\x08\x08\r\n"
    assert output_line(b"abc") not in echo
    assert output_line(b"abc") in echo + b"abc\r\npdp1183$ "


def test_foreground_job_waits_for_its_echo() -> None:
    end = next(end for keys, end, _ in STEPS if keys.startswith(SECOND_JOB))
    assert not re.search(end, SECOND_JOB)
    assert re.search(end, SECOND_JOB + b"\r\n")


def test_fg_reply_holds_the_job() -> None:
    expected = next(expected for keys, _, expected in STEPS if keys.startswith(b"fg"))
    assert expected in reply_to(b"fg\r", b"fg\r\n" + FIRST_JOB + b" \r\npdp1183$ ")
