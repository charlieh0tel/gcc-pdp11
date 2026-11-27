"""Run the smoosh shell tests with a shell on a 2.11BSD SIMH guest.

run IMAGE_DIR SUITE_DIR BIN_DIR RESULTS_DIR
    SUITE_DIR is the suite's tests/shell. BIN_DIR holds the shell under test as
    `dash`, the guest timeout helper as `timeout`, and the suite's helpers argv,
    fds, getenv, and readdir. IMAGE_DIR is a scratch copy of the kit image, with
    TRANSFER_DISK attached as the second drive, as for simhserver.py.

The host writes a tar of everything to the transfer disk, and the guest runs each
test as the suite's shell_tests.sh does: in an empty directory, with TEST_SHELL
and TEST_UTIL exported, and stdin from /dev/null. The guest writes a tar of the
results back to the transfer disk, which the host reads after shutdown. A test
passes if its exit status matches NAME.ec (default 0), and its stdout and stderr
match NAME.out and NAME.err where those exist. RESULTS_DIR gets each test's
output, a NAME.diff for each failure, and SUMMARY_FILE. Failing tests do not make
the exit status nonzero; a transfer or guest error does.
"""

import argparse
import difflib
import io
import os
import re
import sys
import tarfile
from dataclasses import dataclass, field
from pathlib import Path

from guest import Console, GuestError, bsd_sum, parse_sum
from simhserver import BLOCK_BYTES, LABEL_BLOCKS, TRANSFER_DEVICE, TRANSFER_DISK

GUEST_DIRECTORY = "/usr/smoosh"
GUEST_PATH = "/bin:/usr/bin:/usr/ucb"
# Files the guest reads and writes, relative to GUEST_DIRECTORY.
INPUT_TAR = "in.tar"
OUTPUT_TAR = "out.tar"
RUNNER = "run.sh"
TESTS = "t"
UTIL = "util"
RESULTS = "r"
WORK = "w"
SHELL_NAME = "dash"
TIMEOUT_NAME = "timeout"
UTIL_NAMES = ("argv", "fds", "getenv", "readdir")
SUMMARY_FILE = "summary.txt"
# Results go after the input on the transfer disk, at OUTPUT_BLOCK.
OUTPUT_BLOCK = LABEL_BLOCKS + 2048
OUTPUT_LIMIT_BLOCKS = 4096
TEST_TIMEOUT_SECONDS = 30
RUN_TIMEOUT_SECONDS = 7200
COPY_TIMEOUT_SECONDS = 300
TIMEOUT_SUFFIX = ".timeout"
# Tests run as TEST_USER, with the uid and gid it has on pdp1183 and pdp1153. The
# kit image has KIT_USER at that uid, which the entry replaces.
TEST_USER = "ch"
KIT_USER = "test"
MASTER_PASSWD = "/etc/master.passwd"
PASSWD = "/etc/passwd"
TEST_USER_ENTRY = f"{TEST_USER}:*:100:10::0:0:{TEST_USER}:{GUEST_DIRECTORY}:/bin/sh"
TAR_MODE_EXECUTABLE = 0o755
TAR_MODE_FILE = 0o644


@dataclass
class Outcome:
    """The result of one test; `reasons` is empty if it passed."""

    name: str
    reasons: list[str] = field(default_factory=list)
    # Unified diffs of stdout and stderr against what was expected.
    diff: str = ""

    @property
    def passed(self) -> bool:
        return not self.reasons


def suite_test_names(suite_dir: Path) -> list[str]:
    """Return the names of the suite's tests, in the order the suite runs them."""
    return sorted(path.name.removesuffix(".test") for path in suite_dir.glob("*.test"))


def guest_script(names: list[str], timeout_seconds: int) -> str:
    """Return a Bourne shell script that runs each test and saves its results."""
    base = GUEST_DIRECTORY
    lines = [
        f"PATH={GUEST_PATH}",
        f"HOME={base}",
        f"TEST_SHELL={base}/{SHELL_NAME}",
        f"TEST_UTIL={base}/{UTIL}",
        "export PATH HOME TEST_SHELL TEST_UTIL",
    ]
    for name in names:
        result = f"{base}/{RESULTS}/{name}"
        command = (
            f"{base}/{UTIL}/{TIMEOUT_NAME} {timeout_seconds} {result}{TIMEOUT_SUFFIX} "
            f"{base}/{SHELL_NAME} {base}/{TESTS}/{name}.test "
            f"</dev/null >{result}.out 2>{result}.err"
        )
        lines += [
            f"echo {name}",
            f"rm -rf {base}/{WORK}; mkdir {base}/{WORK}; cd {base}/{WORK}",
            command,
            f"echo $? >{result}.ec",
            f"cd {base}",
        ]
    lines.append(f"rm -rf {base}/{WORK}")
    return "\n".join(lines) + "\n"


def pack(files: dict[str, tuple[bytes, int]]) -> bytes:
    """Return a tar of regular files, mapping each name to its data and mode."""
    buffer = io.BytesIO()
    with tarfile.open(fileobj=buffer, mode="w", format=tarfile.USTAR_FORMAT) as tar:
        for name, (data, mode) in files.items():
            info = tarfile.TarInfo(name)
            info.size = len(data)
            info.mode = mode
            tar.addfile(info, io.BytesIO(data))
    return buffer.getvalue()


def unpack(data: bytes) -> dict[str, bytes]:
    """Return the regular files in a tar, by name without any leading ./ or dirs."""
    files = {}
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as tar:
        for member in tar:
            if not member.isfile():
                continue
            source = tar.extractfile(member)
            if source is None:
                raise GuestError(f"{member.name}: unreadable in result tar")
            files[os.path.basename(member.name)] = source.read()
    return files


def expected_status(text: bytes | None) -> int:
    """Return the expected exit status from the contents of NAME.ec, if any."""
    if text is None or not text.strip():
        return 0
    return int(text.strip())


def unified(label: str, expected: bytes, actual: bytes) -> str:
    """Return a unified diff of expected and actual output."""
    lines = difflib.unified_diff(
        expected.decode("latin-1").splitlines(keepends=True),
        actual.decode("latin-1").splitlines(keepends=True),
        f"expected {label}",
        f"actual {label}",
    )
    return "".join(line if line.endswith("\n") else line + "\n" for line in lines)


def judge(name: str, expected: dict[str, bytes], actual: dict[str, bytes]) -> Outcome:
    """Compare one test's results with the suite's expectations.

    Both map a suffix (.ec, .out, .err) to the file's contents; actual also has
    TIMEOUT_SUFFIX if the test timed out. A missing actual file counts as empty.
    """
    outcome = Outcome(name)
    if TIMEOUT_SUFFIX in actual:
        outcome.reasons.append("timeout")
    want = expected_status(expected.get(".ec"))
    got_text = actual.get(".ec", b"").strip()
    got = int(got_text) if got_text.isdigit() else None
    if got != want:
        outcome.reasons.append(f"status {got} (expected {want})")
    for suffix, label in ((".out", "stdout"), (".err", "stderr")):
        if suffix in expected and expected[suffix] != actual.get(suffix, b""):
            outcome.reasons.append(label)
            outcome.diff += unified(label, expected[suffix], actual.get(suffix, b""))
    return outcome


def judge_all(
    suite_dir: Path, names: list[str], results: dict[str, bytes]
) -> list[Outcome]:
    """Judge every test against the result files from the guest."""
    outcomes = []
    for name in names:
        expected = {}
        for suffix in (".ec", ".out", ".err"):
            path = suite_dir / f"{name}{suffix}"
            if path.exists():
                expected[suffix] = path.read_bytes()
        actual = {
            suffix: results[f"{name}{suffix}"]
            for suffix in (".ec", ".out", ".err", TIMEOUT_SUFFIX)
            if f"{name}{suffix}" in results
        }
        outcomes.append(judge(name, expected, actual))
    return outcomes


def summary(outcomes: list[Outcome]) -> str:
    """Return the summary: counts, then one line per failing test."""
    failed = [outcome for outcome in outcomes if not outcome.passed]
    stderr_only = [outcome for outcome in failed if outcome.reasons == ["stderr"]]
    lines = [
        f"passed {len(outcomes) - len(failed)} of {len(outcomes)}",
        f"failed {len(failed)}, of which only stderr differs: {len(stderr_only)}",
    ]
    lines += [
        f"FAIL {outcome.name}: {', '.join(outcome.reasons)}" for outcome in failed
    ]
    return "\n".join(lines) + "\n"


def write_results(
    results_dir: Path, results: dict[str, bytes], outcomes: list[Outcome]
) -> None:
    """Save the guest's result files, the diffs, and the summary."""
    results_dir.mkdir(parents=True, exist_ok=True)
    for name, data in results.items():
        (results_dir / name).write_bytes(data)
    for outcome in outcomes:
        if outcome.diff:
            (results_dir / f"{outcome.name}.diff").write_text(outcome.diff)
    (results_dir / SUMMARY_FILE).write_text(summary(outcomes))


def guest_input(suite_dir: Path, bin_dir: Path, names: list[str]) -> bytes:
    """Return the tar the guest unpacks in GUEST_DIRECTORY."""
    files = {
        SHELL_NAME: ((bin_dir / SHELL_NAME).read_bytes(), TAR_MODE_EXECUTABLE),
        RUNNER: (guest_script(names, TEST_TIMEOUT_SECONDS).encode(), TAR_MODE_FILE),
    }
    for util in (TIMEOUT_NAME, *UTIL_NAMES):
        files[f"{UTIL}/{util}"] = ((bin_dir / util).read_bytes(), TAR_MODE_EXECUTABLE)
    for name in names:
        files[f"{TESTS}/{name}.test"] = (
            (suite_dir / f"{name}.test").read_bytes(),
            TAR_MODE_FILE,
        )
    return pack(files)


def write_transfer(image_dir: Path, data: bytes) -> int:
    """Write the input tar after the label on the transfer disk; return its blocks."""
    blocks = -(-len(data) // BLOCK_BYTES)
    if LABEL_BLOCKS + blocks > OUTPUT_BLOCK:
        raise GuestError(f"input of {blocks} blocks overlaps the output")
    with open(image_dir / TRANSFER_DISK, "r+b") as disk:
        disk.seek(LABEL_BLOCKS * BLOCK_BYTES)
        disk.write(data.ljust(blocks * BLOCK_BYTES, b"\0"))
        disk.write(bytes(OUTPUT_LIMIT_BLOCKS * BLOCK_BYTES))
    return blocks


def read_transfer(image_dir: Path, size: int) -> bytes:
    """Read the output tar that the guest wrote to the transfer disk."""
    with open(image_dir / TRANSFER_DISK, "rb") as disk:
        disk.seek(OUTPUT_BLOCK * BLOCK_BYTES)
        return disk.read(size)


def parse_size(output: bytes) -> int:
    """Return the byte count from the output of `wc -c` on a single file."""
    match = re.search(rb"^\s*(\d+)\s+\S+\s*$", output.replace(b"\r", b""), re.MULTILINE)
    if match is None:
        raise GuestError(f"no size in {output!r}")
    return int(match.group(1))


def run_on_guest(
    console: Console, input_tar: bytes, input_blocks: int
) -> tuple[int, int]:
    """Unpack the input, run the tests, and write the output; return (size, sum)."""
    base = GUEST_DIRECTORY
    console.run(f"rm -rf {base}; mkdir {base}; cd {base}")
    console.run(f"mkdir {TESTS} {UTIL} {RESULTS}")
    console.run(
        f"/bin/dd if={TRANSFER_DEVICE} of={INPUT_TAR} bs={BLOCK_BYTES} "
        f"skip={LABEL_BLOCKS} count={input_blocks} 2>/dev/null",
        COPY_TIMEOUT_SECONDS,
    )
    guest_sum = parse_sum(console.run(f"/usr/bin/sum {INPUT_TAR}"))
    if guest_sum != bsd_sum(input_tar.ljust(input_blocks * BLOCK_BYTES, b"\0")):
        raise GuestError(f"{INPUT_TAR}: sum mismatch: guest {guest_sum}")
    console.run(f"tar xf {INPUT_TAR} 2>&1; rm -f {INPUT_TAR}", COPY_TIMEOUT_SECONDS)
    console.run("ls -l /bin/printf /usr/bin/printf /usr/ucb/printf 2>&1")
    # The guest console takes lines of up to about 200 characters.
    console.run(f"grep -v '^{KIT_USER}:' {MASTER_PASSWD} >{MASTER_PASSWD}.new")
    console.run(f"echo '{TEST_USER_ENTRY}' >>{MASTER_PASSWD}.new")
    console.run(f"mv {MASTER_PASSWD}.new {MASTER_PASSWD}; chmod 600 {MASTER_PASSWD}")
    # mkpasswd -p writes FILE.orig in passwd format and FILE.dir and FILE.pag;
    # getpwnam reads /etc/passwd and its database.
    console.run(f"/sbin/mkpasswd -p {MASTER_PASSWD} 2>&1")
    console.run(f"mv {MASTER_PASSWD}.orig {PASSWD}")
    console.run(
        f"mv {MASTER_PASSWD}.dir {PASSWD}.dir; mv {MASTER_PASSWD}.pag {PASSWD}.pag"
    )
    console.run(f"chown -R {TEST_USER} {base}")
    console.run(
        f"su {TEST_USER} -c '/bin/sh {base}/{RUNNER}' 2>&1 | tail -1",
        RUN_TIMEOUT_SECONDS,
    )
    console.run(
        f"cd {RESULTS}; tar cf ../{OUTPUT_TAR} . 2>&1; cd ..", COPY_TIMEOUT_SECONDS
    )
    size = parse_size(console.run(f"wc -c {OUTPUT_TAR}"))
    if size > OUTPUT_LIMIT_BLOCKS * BLOCK_BYTES:
        raise GuestError(f"{OUTPUT_TAR}: {size} bytes is too big")
    output_sum = parse_sum(console.run(f"/usr/bin/sum {OUTPUT_TAR}"))
    console.run(
        f"/bin/dd if={OUTPUT_TAR} of={TRANSFER_DEVICE} bs={BLOCK_BYTES} "
        f"seek={OUTPUT_BLOCK} conv=sync 2>/dev/null",
        COPY_TIMEOUT_SECONDS,
    )
    console.run(f"cd /; rm -rf {base}")
    return size, output_sum


def run(image_dir: Path, suite_dir: Path, bin_dir: Path, results_dir: Path) -> None:
    """Run the suite on a guest and save the results."""
    names = suite_test_names(suite_dir)
    input_tar = guest_input(suite_dir, bin_dir, names)
    input_blocks = write_transfer(image_dir, input_tar)
    console = Console(str(image_dir))
    try:
        console.boot()
        size, output_sum = run_on_guest(console, input_tar, input_blocks)
        console.shutdown()
    finally:
        console.kill()
    output_tar = read_transfer(image_dir, size)
    if bsd_sum(output_tar) != output_sum:
        raise GuestError(f"{OUTPUT_TAR}: sum mismatch: guest {output_sum}")
    outcomes = judge_all(suite_dir, names, unpack(output_tar))
    write_results(results_dir, unpack(output_tar), outcomes)
    print(summary(outcomes), end="")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    run_parser = commands.add_parser("run")
    for argument in ("image_dir", "suite_dir", "bin_dir", "results_dir"):
        run_parser.add_argument(argument, type=Path)
    args = parser.parse_args()
    try:
        run(args.image_dir, args.suite_dir, args.bin_dir, args.results_dir)
    except GuestError as error:
        print(f"smoosh.py: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
