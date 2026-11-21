"""Use oksh line editing and job control over telnet on a running 2.11BSD machine.

okshtest.py HOST DIRECTORY
    Start the uploaded oksh in DIRECTORY, edit and recall lines in emacs and vi
    modes, then run a job in the background, bring it to the foreground, start
    another, stop it with control-Z, continue it in the background, and kill it.
    The password comes from the PDP11_PASSWORD environment variable, and the
    account from PDP11_USER (default ch).
"""

import argparse
import os
import sys

from dashtest import check_step
from guest import GuestError
from remote import DEFAULT_USER, PROMPT, Telnet

# The default PS1 is the host name and "$ ".
OKSH_PROMPT = rb"\$ $"
LINE_END = b"\r"
ESCAPE = b"\x1b"
CONTROL_A = b"\x01"
CONTROL_B = b"\x02"
CONTROL_D = b"\x04"
CONTROL_E = b"\x05"
CONTROL_P = b"\x10"
CONTROL_W = b"\x17"
CONTROL_Z = b"\x1a"
# What check_step finds after a command that prints nothing: the next prompt.
PROMPT_TEXT = b"$ "
# The background jobs. fg waits for the first; the second is stopped.
FIRST_JOB = b"sleep 20"
SECOND_JOB = b"sleep 30"


def output_line(text: bytes) -> bytes:
    """A whole line of command output, which the redrawn input line cannot hold."""
    return b"\r\n" + text + b"\r\n"


# (keys typed, regex that ends their output, text that must appear in it)
STEPS = (
    (b"set -o emacs" + LINE_END, OKSH_PROMPT, PROMPT_TEXT),
    # Two control-B, then a inserted before bc.
    (b"echo bc" + CONTROL_B * 2 + b"a" + LINE_END, OKSH_PROMPT, output_line(b"abc")),
    # control-P recalls that line, control-A and control-E move, d is appended.
    (
        CONTROL_P + CONTROL_A + CONTROL_E + b"d" + LINE_END,
        OKSH_PROMPT,
        output_line(b"abcd"),
    ),
    (b"echo keep drop" + CONTROL_W + LINE_END, OKSH_PROMPT, output_line(b"keep")),
    (b"set -o vi" + LINE_END, OKSH_PROMPT, PROMPT_TEXT),
    # Escape to command mode, x deletes the last character.
    (b"echo xyz" + ESCAPE + b"x" + LINE_END, OKSH_PROMPT, output_line(b"xy")),
    # k recalls the previous line.
    (ESCAPE + b"k" + LINE_END, OKSH_PROMPT, output_line(b"xy")),
    (FIRST_JOB + b" &" + LINE_END, OKSH_PROMPT, b"[1]"),
    (b"jobs" + LINE_END, OKSH_PROMPT, b"Running"),
    # fg prints the job, waits for it, and leaves no job behind.
    (b"fg" + LINE_END, OKSH_PROMPT, FIRST_JOB),
    (b"jobs; echo none" + LINE_END, OKSH_PROMPT, output_line(b"none")),
    # A foreground job prints only the end of its echoed line.
    (SECOND_JOB + LINE_END, SECOND_JOB + rb"\r?\n", b"\n"),
    (CONTROL_Z, OKSH_PROMPT, b"Suspended"),
    (b"bg" + LINE_END, OKSH_PROMPT, b"[1] " + SECOND_JOB),
    (b"kill %1; sleep 1; jobs" + LINE_END, OKSH_PROMPT, b"Terminated"),
)


def run_steps(session: Telnet) -> None:
    """Start oksh, check each step, and leave with end of file."""
    session.send_keys(b"./oksh -i" + LINE_END)
    session.expect(OKSH_PROMPT)
    for keys, end, expected in STEPS:
        check_step(session, keys, end, expected)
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
        run_steps(session)
    except GuestError as error:
        sys.exit(f"{args.host}: {error}")
    print(f"{args.host} oksh interactive: ok")
    session.close()


if __name__ == "__main__":
    main()
