"""Use dash interactively over telnet on a running 2.11BSD machine.

dashtest.py HOST DIRECTORY
    Start the uploaded dash in DIRECTORY, type commands at its prompt, and check
    the results. Then run a job in the background, bring it to the foreground,
    stop it with control-Z, continue it in the background, and kill it. The password comes from the PDP11_PASSWORD environment variable,
    and the account from PDP11_USER.
"""

import argparse
import re
import sys

from guest import GuestError
from remote import PROMPT, MissingCredentials, Telnet, credentials

DASH_PROMPT = rb"\$ $"
CONTROL_D = b"\x04"
CONTROL_Z = b"\x1a"
LINE_END = b"\r\n"
# The background job, which fg prints before it waits.
JOB = b"sleep 30"
# (line typed at the prompt, text that must appear in its output)
COMMANDS = (
    (b"echo $((6 * 7))", b"42"),
    (b"x=world; echo hello $x", b"hello world"),
    (b"f() { echo called $1; }; f now", b"called now"),
    (b"echo one two | wc -w", b"2"),
    (b"false; echo status $?", b"status 1"),
    (b"no_such_command_here; echo after $?", b"after 127"),
)
# (keys typed, regex that ends their output, text that must appear in it)
JOB_CONTROL = (
    # dash prints nothing when it starts a background job.
    (JOB + b" & jobs" + LINE_END, DASH_PROMPT, b"Running"),
    (b"fg" + LINE_END, re.escape(JOB) + rb"\r?\n", JOB),
    (CONTROL_Z, DASH_PROMPT, b"Stopped"),
    (b"bg" + LINE_END, DASH_PROMPT, b"[1] " + JOB),
    (b"jobs" + LINE_END, DASH_PROMPT, b"Running"),
    (b"kill %1; sleep 1; jobs" + LINE_END, DASH_PROMPT, b"Terminated"),
)


def reply_to(keys: bytes, output: bytes) -> bytes:
    """Return the output after the echo of the typed keys, or all of it."""
    return output.split(keys.strip(), 1)[-1]


def check_step(session: Telnet, keys: bytes, end: bytes, expected: bytes) -> None:
    """Type keys, wait for end, and check that the reply holds expected."""
    session.send_keys(keys)
    reply = reply_to(keys, session.expect(end))
    if expected not in reply:
        raise GuestError(f"{keys!r} printed {reply!r}")


def run_commands(session: Telnet) -> None:
    """Start dash, check each command and job control, and leave with end of file."""
    session.send_keys(b"./dash -i" + LINE_END)
    session.expect(DASH_PROMPT)
    for command, expected in COMMANDS:
        check_step(session, command + LINE_END, DASH_PROMPT, expected)
    for keys, end, expected in JOB_CONTROL:
        check_step(session, keys, end, expected)
    session.send_keys(CONTROL_D)
    session.expect(PROMPT)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host")
    parser.add_argument("directory")
    args = parser.parse_args()
    try:
        user, password = credentials()
    except MissingCredentials as error:
        sys.exit(f"dashtest: {error}")
    session = Telnet(args.host, user, password)
    session.run(f"cd {args.directory}")
    try:
        run_commands(session)
    except GuestError as error:
        sys.exit(f"{args.host}: {error}")
    print(f"{args.host} dash interactive: ok")
    session.close()


if __name__ == "__main__":
    main()
