"""Use dash interactively over telnet on a running 2.11BSD machine.

dashtest.py HOST DIRECTORY
    Start the uploaded dash in DIRECTORY, type commands at its prompt, and check
    the results. The password comes from the PDP11_PASSWORD environment variable,
    and the account from PDP11_USER (default ch).
"""

import argparse
import os
import sys

from guest import GuestError
from remote import DEFAULT_USER, PROMPT, Telnet

DASH_PROMPT = rb"\$ $"
CONTROL_D = b"\x04"
# (line typed at the prompt, text that must appear in its output)
COMMANDS = (
    (b"echo $((6 * 7))", b"42"),
    (b"x=world; echo hello $x", b"hello world"),
    (b"f() { echo called $1; }; f now", b"called now"),
    (b"echo one two | wc -w", b"2"),
    (b"false; echo status $?", b"status 1"),
    (b"no_such_command_here; echo after $?", b"after 127"),
)


def run_commands(session: Telnet) -> None:
    """Start dash, check each command, and leave with end of file."""
    session.send_keys(b"./dash -i\r\n")
    session.expect(DASH_PROMPT)
    for command, expected in COMMANDS:
        session.send_keys(command + b"\r\n")
        output = session.expect(DASH_PROMPT)
        reply = output.split(command, 1)[-1]
        if expected not in reply:
            raise GuestError(f"{command!r} printed {reply!r}")
    session.send_keys(CONTROL_D)
    session.expect(PROMPT)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host")
    parser.add_argument("directory")
    args = parser.parse_args()
    user = os.environ.get("PDP11_USER", DEFAULT_USER)
    session = Telnet(args.host, user, os.environ["PDP11_PASSWORD"])
    session.run(f"cd {args.directory}")
    try:
        run_commands(session)
    except GuestError as error:
        sys.exit(f"{args.host}: {error}")
    print(f"{args.host} dash interactive: ok")
    session.close()


if __name__ == "__main__":
    main()
