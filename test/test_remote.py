"""Tests for the remote helpers that do not need a machine."""

import re

import pytest

from guest import GuestError
from remote import (
    DO,
    DONT,
    ECHO,
    IAC,
    PROMPT,
    SUPPRESS_GO_AHEAD,
    WILL,
    WONT,
    MissingCredentials,
    credentials,
    last_output_line,
    negotiation_reply,
    split_remote_name,
    split_telnet,
)

# An option no normal client enables: terminal type.
TERMINAL_TYPE = 24


def test_accepts_server_echo() -> None:
    assert negotiation_reply(WILL, ECHO) == bytes([IAC, DO, ECHO])


def test_accepts_suppress_go_ahead_both_ways() -> None:
    assert negotiation_reply(WILL, SUPPRESS_GO_AHEAD) == bytes(
        [IAC, DO, SUPPRESS_GO_AHEAD]
    )
    assert negotiation_reply(DO, SUPPRESS_GO_AHEAD) == bytes(
        [IAC, WILL, SUPPRESS_GO_AHEAD]
    )


def test_refuses_other_options() -> None:
    assert negotiation_reply(DO, TERMINAL_TYPE) == bytes([IAC, WONT, TERMINAL_TYPE])
    assert negotiation_reply(WILL, TERMINAL_TYPE) == bytes([IAC, DONT, TERMINAL_TYPE])


def test_split_telnet_separates_text_and_replies() -> None:
    data = b"ab" + bytes([IAC, WILL, ECHO]) + b"cd"
    assert split_telnet(data) == (b"abcd", bytes([IAC, DO, ECHO]))


def test_split_telnet_keeps_text_without_negotiation() -> None:
    assert split_telnet(b"login: ") == (b"login: ", b"")


def test_split_remote_name_default() -> None:
    assert split_remote_name("/a/b/hello.0410") == ("/a/b/hello.0410", "hello.0410")


def test_split_remote_name_explicit() -> None:
    assert split_remote_name("/a/hello=gcc.hello") == ("/a/hello", "gcc.hello")


def test_last_output_line() -> None:
    assert last_output_line(b"ok x\r\nabi: ok\r\nexit=0\r\n") == "abi: ok"


def test_last_output_line_ignores_nul_padding() -> None:
    assert last_output_line(b"hello, world\r\0\nexit=0\r\n") == "hello, world"


@pytest.mark.parametrize("output", [b"exit=0\n", b"no status\n"])
def test_last_output_line_needs_a_line_and_a_status(output: bytes) -> None:
    with pytest.raises(GuestError):
        last_output_line(output)


def test_prompt_matches_shell_prompt_at_end() -> None:
    assert re.search(PROMPT, b"Welcome\r\n\r\n[pdp1153] % ")


def test_prompt_ignores_login_banner() -> None:
    assert not re.search(PROMPT, b"Last login: Fri\r\n2.11 BSD UNIX\r\n")


def test_credentials_returns_user_and_password() -> None:
    environment = {"PDP11_USER": "user", "PDP11_PASSWORD": "secret"}
    assert credentials(environment) == ("user", "secret")


@pytest.mark.parametrize(
    ("environment", "message"),
    [
        ({"PDP11_PASSWORD": "secret"}, "PDP11_USER not set"),
        ({"PDP11_USER": "user"}, "PDP11_PASSWORD not set"),
        ({}, "PDP11_USER and PDP11_PASSWORD not set"),
        ({"PDP11_USER": "", "PDP11_PASSWORD": "secret"}, "PDP11_USER not set"),
    ],
)
def test_credentials_names_missing_variables(
    environment: dict[str, str], message: str
) -> None:
    with pytest.raises(MissingCredentials, match=message):
        credentials(environment)
