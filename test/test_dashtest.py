"""Tests for the interactive dash session data that do not need a machine."""

import re

from dashtest import COMMANDS, CONTROL_Z, DASH_PROMPT, JOB, JOB_CONTROL, reply_to


def test_prompt_matches_dash_at_end_of_output() -> None:
    assert re.search(DASH_PROMPT, b"42\r\n$ ")


def test_prompt_ignores_dollar_within_a_line() -> None:
    assert not re.search(DASH_PROMPT, b"cost $5\r\n")


def test_each_command_expects_output() -> None:
    assert all(command and expected for command, expected in COMMANDS)


def test_each_job_control_step_expects_output() -> None:
    assert all(keys and end and expected for keys, end, expected in JOB_CONTROL)


def test_fg_waits_for_the_job_it_prints_not_its_own_echo() -> None:
    end = next(end for keys, end, _ in JOB_CONTROL if keys.startswith(b"fg"))
    assert not re.search(end, b"fg\r\n")
    assert re.search(end, b"fg\r\n" + JOB + b"\r\n")


def test_reply_starts_after_the_echoed_command() -> None:
    assert reply_to(b"jobs\r\n", b"jobs\r\n[1] + Running\r\n$ ") == (
        b"\r\n[1] + Running\r\n$ "
    )


def test_reply_to_unechoed_key_is_all_output() -> None:
    output = b"^Z[1] + Stopped sleep 30\r\n$ "
    assert reply_to(CONTROL_Z, output) == output
