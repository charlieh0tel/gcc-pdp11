"""Tests for the interactive dash session data that do not need a machine."""

import re

from dashtest import COMMANDS, DASH_PROMPT


def test_prompt_matches_dash_at_end_of_output() -> None:
    assert re.search(DASH_PROMPT, b"42\r\n$ ")


def test_prompt_ignores_dollar_within_a_line() -> None:
    assert not re.search(DASH_PROMPT, b"cost $5\r\n")


def test_each_command_expects_output() -> None:
    assert all(command and expected for command, expected in COMMANDS)
