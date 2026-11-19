"""Tests for the smoosh suite driver that do not need a simulator."""

from pathlib import Path

import pytest

from guest import GuestError
from simhserver import BLOCK_BYTES, LABEL_BLOCKS, TRANSFER_DISK
from smoosh import (
    OUTPUT_BLOCK,
    OUTPUT_LIMIT_BLOCKS,
    SUMMARY_FILE,
    TIMEOUT_SUFFIX,
    Outcome,
    expected_status,
    guest_script,
    judge,
    judge_all,
    pack,
    parse_size,
    read_transfer,
    suite_test_names,
    summary,
    unpack,
    write_results,
    write_transfer,
)

DISK_BLOCKS = OUTPUT_BLOCK + OUTPUT_LIMIT_BLOCKS


def test_test_names_sorted(tmp_path: Path) -> None:
    for name in ("b.x.test", "a.y.test", "a.y.out", "c.err"):
        (tmp_path / name).write_text("")
    assert suite_test_names(tmp_path) == ["a.y", "b.x"]


def test_guest_script_runs_each_test() -> None:
    script = guest_script(["one", "two"], 7)
    assert "export PATH HOME TEST_SHELL TEST_UTIL\n" in script
    assert script.count("/usr/smoosh/util/timeout 7 ") == 2
    assert (
        "/usr/smoosh/dash /usr/smoosh/t/two.test </dev/null "
        ">/usr/smoosh/r/two.out 2>/usr/smoosh/r/two.err\n" in script
    )
    assert "echo $? >/usr/smoosh/r/one.ec\n" in script
    assert script.endswith("rm -rf /usr/smoosh/w\n")


def test_pack_unpack_round_trip() -> None:
    files = {"dash": (b"\x01\x02", 0o755), "t/a.test": (b"echo a\n", 0o644)}
    assert unpack(pack(files)) == {"dash": b"\x01\x02", "a.test": b"echo a\n"}


def test_unpack_ignores_trailing_data() -> None:
    data = pack({"a": (b"x", 0o644)}) + b"junk" * 300
    assert unpack(data) == {"a": b"x"}


@pytest.mark.parametrize(
    ("text", "status"), [(None, 0), (b"", 0), (b"\n", 0), (b"1\n", 1), (b" 0\n", 0)]
)
def test_expected_status(text: bytes | None, status: int) -> None:
    assert expected_status(text) == status


def test_judge_pass() -> None:
    outcome = judge("t", {".out": b"hi\n"}, {".out": b"hi\n", ".ec": b"0\n"})
    assert outcome.passed
    assert outcome.diff == ""


def test_judge_ignores_output_without_expectation() -> None:
    assert judge("t", {}, {".out": b"x\n", ".err": b"y\n", ".ec": b"0\n"}).passed


def test_judge_status_mismatch() -> None:
    outcome = judge("t", {".ec": b"1\n"}, {".ec": b"0\n"})
    assert outcome.reasons == ["status 0 (expected 1)"]


def test_judge_missing_status() -> None:
    assert judge("t", {}, {}).reasons == ["status None (expected 0)"]


def test_judge_timeout_and_output() -> None:
    outcome = judge(
        "t",
        {".out": b"a\n", ".err": b"e\n"},
        {".ec": b"137\n", TIMEOUT_SUFFIX: b"", ".out": b"b"},
    )
    assert outcome.reasons == ["timeout", "status 137 (expected 0)", "stdout", "stderr"]
    assert "-a\n+b\n" in outcome.diff
    assert "--- expected stderr\n" in outcome.diff


def test_judge_all_reads_suite(tmp_path: Path) -> None:
    (tmp_path / "a.test").write_text("")
    (tmp_path / "a.out").write_text("x\n")
    (tmp_path / "a.ec").write_text("1\n")
    results = {"a.out": b"x\n", "a.ec": b"1\n", "b.ec": b"0\n"}
    outcomes = judge_all(tmp_path, ["a"], results)
    assert [outcome.passed for outcome in outcomes] == [True]


def test_summary_counts() -> None:
    outcomes = [Outcome("a"), Outcome("b", ["stderr"]), Outcome("c", ["timeout"])]
    assert summary(outcomes) == (
        "passed 1 of 3\n"
        "failed 2, of which only stderr differs: 1\n"
        "FAIL b: stderr\n"
        "FAIL c: timeout\n"
    )


def test_write_results(tmp_path: Path) -> None:
    outcomes = [Outcome("a"), Outcome("b", ["stdout"], "diff\n")]
    write_results(tmp_path / "r", {"a.ec": b"0\n"}, outcomes)
    assert (tmp_path / "r" / "a.ec").read_bytes() == b"0\n"
    assert (tmp_path / "r" / "b.diff").read_text() == "diff\n"
    assert not (tmp_path / "r" / "a.diff").exists()
    assert (tmp_path / "r" / SUMMARY_FILE).read_text().startswith("passed 1 of 2\n")


def test_parse_size() -> None:
    assert parse_size(b"wc -c out.tar\r\n   20480 out.tar\r\n") == 20480


def test_parse_size_missing() -> None:
    with pytest.raises(GuestError):
        parse_size(b"wc: out.tar: not found\n")


def test_transfer_layout(tmp_path: Path) -> None:
    disk = tmp_path / TRANSFER_DISK
    disk.write_bytes(b"\xff" * (DISK_BLOCKS * BLOCK_BYTES))
    assert write_transfer(tmp_path, b"a" * (BLOCK_BYTES + 1)) == 2
    data = disk.read_bytes()
    assert data[: LABEL_BLOCKS * BLOCK_BYTES] == b"\xff" * (LABEL_BLOCKS * BLOCK_BYTES)
    start = LABEL_BLOCKS * BLOCK_BYTES
    assert data[start : start + BLOCK_BYTES + 2] == b"a" * (BLOCK_BYTES + 1) + b"\0"
    assert read_transfer(tmp_path, 4) == bytes(4)


def test_transfer_too_big(tmp_path: Path) -> None:
    (tmp_path / TRANSFER_DISK).write_bytes(bytes(BLOCK_BYTES))
    with pytest.raises(GuestError):
        write_transfer(tmp_path, bytes((OUTPUT_BLOCK - LABEL_BLOCKS + 1) * BLOCK_BYTES))
