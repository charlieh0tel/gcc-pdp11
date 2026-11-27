"""Edit a file with kilo over telnet on a running 2.11BSD machine.

kilotest.py HOST DIRECTORY FILE...
    Upload each FILE, a kilo binary, and run the same editing session with it.
    The password comes from the PDP11_PASSWORD environment variable, and the
    account from PDP11_USER.
"""

import argparse
import os
import re
import sys
from collections.abc import Iterator

from guest import GuestError
from remote import END_COMMAND, MissingCredentials, Telnet, credentials, put

CURSOR_QUERY = rb"\x1b\[6n"
SCREEN_ROWS = 24
SCREEN_COLUMNS = 80
# kilo asks for the position, moves to the far corner, and asks again.
CURSOR_REPLIES = (b"\x1b[1;1R", b"\x1b[%d;%dR" % (SCREEN_ROWS, SCREEN_COLUMNS))
SHELL_PROMPT = rb"% $"
EDIT_FILE = "k.c"
ENTER = b"\r"
ESCAPE = b"\x1b"
UP_ARROW = b"\x1b[A"
CONTROL_F = b"\x06"
CONTROL_Q = b"\x11"
CONTROL_S = b"\x13"
EXPECTED_TEXT = b"int x = 42;\n/* note */\n\n"
# (keys, what the screen must then show) for each step of the session.
EDIT_STEPS = (
    (b"int x = 42;" + ENTER, rb"2 lines \(modified\) +2/2"),
    (b"/* note */" + ENTER, rb"3 lines \(modified\) +3/3"),
    (UP_ARROW, rb"3 lines \(modified\) +2/3"),
    (CONTROL_S, rb"%d bytes written on disk" % len(EXPECTED_TEXT)),
    (CONTROL_F, rb"Search: "),
    (b"42", rb"Search: 42"),
    # A bare ESC ends the search, and the cursor goes back to where it was.
    (ESCAPE, rb"\x1b\[2;1H"),
)
# Colors of the syntax highlighter: type keyword, number, and comment.
HIGHLIGHTS = (rb"\x1b\[32mint", rb"\x1b\[31m42", rb"\x1b\[36m/\* note \*/")


def cursor_replies() -> Iterator[bytes]:
    """Yield the answers to kilo's cursor queries, repeating for each query pair."""
    while True:
        yield from CURSOR_REPLIES


def normalize_text(output: bytes) -> bytes:
    """Return file text as printed through a terminal."""
    return output.replace(b"\r", b"").replace(b"\0", b"")


def without_echo(output: bytes) -> bytes:
    """Return command output without the echoed command, which a slow machine can
    leave after a line of its own."""
    before, marker, after = output.rpartition(END_COMMAND.encode())
    if not marker:
        return before + after
    return after.split(b"\n", 1)[-1]


def wait_for_screen(session: Telnet, replies: Iterator[bytes], pattern: bytes) -> bytes:
    """Answer cursor queries until pattern appears, and return the text seen."""
    seen = b""
    while True:
        part = session.expect(CURSOR_QUERY + b"|" + pattern)
        seen += part
        if not re.search(CURSOR_QUERY + b"$", part):
            return seen
        session.send_keys(next(replies))


def run_session(session: Telnet, binary: str) -> None:
    """Create a file with kilo, check it, and open it again."""
    command = f"./{binary} {EDIT_FILE}"
    replies = cursor_replies()
    session.run(f"rm -f {EDIT_FILE}; chmod 755 {binary}")
    mode_before = without_echo(session.run("stty"))

    session.send_keys(command.encode() + b"\r\n")
    wait_for_screen(session, replies, rb"HELP: Ctrl-S")
    seen = b""
    for keys, pattern in EDIT_STEPS:
        session.send_keys(keys)
        seen += wait_for_screen(session, replies, pattern)
    for highlight in HIGHLIGHTS:
        if not re.search(highlight, seen):
            raise GuestError(f"no highlight {highlight!r}")
    session.send_keys(CONTROL_Q)
    wait_for_screen(session, replies, SHELL_PROMPT)

    text = normalize_text(without_echo(session.run(f"cat {EDIT_FILE}")))
    if text != EXPECTED_TEXT:
        raise GuestError(f"{EDIT_FILE} holds {text!r}")
    mode_after = without_echo(session.run("stty"))
    if mode_after != mode_before:
        raise GuestError(f"terminal mode {mode_after!r}, was {mode_before!r}")

    session.send_keys(command.encode() + b"\r\n")
    wait_for_screen(session, replies, rb"3 lines +1/3")
    session.send_keys(CONTROL_Q)
    wait_for_screen(session, replies, SHELL_PROMPT)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host")
    parser.add_argument("directory")
    parser.add_argument("files", nargs="+")
    args = parser.parse_args()
    try:
        user, password = credentials()
    except MissingCredentials as error:
        sys.exit(f"kilotest: {error}")
    put(args.host, user, password, args.directory, args.files)
    session = Telnet(args.host, user, password)
    session.run(f"cd {args.directory}")
    try:
        for path in args.files:
            binary = os.path.basename(path)
            run_session(session, binary)
            print(f"{args.host} {binary}: ok")
    except GuestError as error:
        sys.exit(f"{args.host}: {error}")
    session.close()


if __name__ == "__main__":
    main()
