"""Tests for the overlay link planning and file parsing that need no tools."""

from pathlib import Path

import pytest

from ovld import (
    CLICK_BYTES,
    MAX_OVERLAYS,
    N_EXT,
    N_TEXT,
    N_UNDF,
    NATIVE_ARGUMENT_LIMIT,
    OBJECT_MAGIC,
    OVERLAY_MAGIC,
    SPLIT_MAGIC,
    STUB_BYTES,
    Layout,
    Linker,
    ObjectFile,
    OverlayError,
    archive_members,
    check_executable,
    check_gnu_output,
    fits,
    in_directories,
    localize,
    map_members,
    pack,
    parse_object,
    plan,
    split_link_command,
)


def words(*values: int) -> bytes:
    return b"".join(value.to_bytes(2, "little") for value in values)


def symbol(string_offset: int, kind: int) -> bytes:
    """An nlist entry: PDP-11 long string offset, type, overlay, value."""
    return (
        words(string_offset >> 16, string_offset & 0xFFFF) + bytes([kind, 0]) + words(0)
    )


def object_file(flag: int = 0, defined: str = "_f", needed: str = "_g") -> bytes:
    """An object with 4 bytes of text, a global function, and an undefined name."""
    text = words(0o240, 0o207)
    relocations = b"" if flag else words(0, 0)
    names = f"{defined}\0{needed}\0".encode()
    strings = (4 + len(names)).to_bytes(4, "little") + names
    symbols = symbol(4, N_EXT | N_TEXT) + symbol(5 + len(defined), N_EXT | N_UNDF)
    header = words(OBJECT_MAGIC, len(text), 0, 0, len(symbols), 0, 0, flag)
    return header + text + relocations + symbols + strings


def item(name: str, text: int, globals_count: int = 0) -> ObjectFile:
    return ObjectFile(name, text, 0, [f"_{name}{n}" for n in range(globals_count)])


def test_object_global_text_symbols() -> None:
    parsed = parse_object("t.o", object_file())
    assert (parsed.text, parsed.globals, parsed.undefined) == (4, ["_f"], ["_g"])


def test_localize_makes_global_text_symbol_local() -> None:
    parsed = parse_object("t.o", localize("t.o", object_file(), {"_f"}))
    assert (parsed.globals, parsed.undefined) == ([], ["_g"])


def test_localize_keeps_other_symbols() -> None:
    assert localize("t.o", object_file(), {"_g", "_h"}) == object_file()


def test_localize_unreferenced_keeps_referenced(tmp_path: Path) -> None:
    linker = Linker(tmp_path)
    linker.add("a.o", object_file(defined="_f", needed="_g"))
    linker.add("b.o", object_file(defined="_g", needed="_h"))
    linker.localize_unreferenced(["a.o", "b.o"])
    assert linker.objects["a.o"].globals == []
    assert linker.objects["b.o"].globals == ["_g"]
    assert parse_object("a.o", (tmp_path / "tmp" / "o0.o").read_bytes()).globals == []


def test_native_refuses_too_many_arguments(tmp_path: Path) -> None:
    with pytest.raises(OverlayError):
        Linker(tmp_path).native(tmp_path / "apout", ["x"] * (NATIVE_ARGUMENT_LIMIT + 1))


def test_check_gnu_output() -> None:
    check_gnu_output("", map_written=True)
    for stderr, written in [
        ("collect2: fatal error: ld terminated with signal 11", True),
        ("", False),
        ("x.o: undefined reference to `f'", True),
    ]:
        with pytest.raises(OverlayError):
            check_gnu_output(stderr, written)


def test_in_directories(tmp_path: Path) -> None:
    (tmp_path / "lib").mkdir()
    assert in_directories(str(tmp_path / "lib" / "libc.a"), [tmp_path / "lib"])
    assert not in_directories(str(tmp_path / "libc.a"), [tmp_path / "lib"])


def test_object_without_relocations() -> None:
    assert parse_object("t.o", object_file(flag=1)).globals == ["_f"]


def test_object_rejects_executable() -> None:
    with pytest.raises(OverlayError):
        parse_object("a.out", words(SPLIT_MAGIC, 0, 0, 0, 0, 0, 0, 0))


def archive_header(name: bytes, size: int, date: int = 0) -> bytes:
    return (
        name.ljust(16)
        + str(date).encode().ljust(12)
        + b"0".ljust(6) * 2
        + b"644".ljust(8)
        + str(size).encode().ljust(10)
        + b"`\n"
    )


def test_archive_short_and_gnu_long_names() -> None:
    table = b"a_very_long_member_name.o/\n"
    data = (
        b"!<arch>\n"
        + archive_header(b"//", len(table))
        + table
        + b"\n"
        + archive_header(b"/0", 2, 7)
        + b"xy"
        + archive_header(b"odd.o/", 1)
        + b"z\n"
    )
    assert archive_members(data) == {
        "a_very_long_member_name.o": (b"xy", 7),
        "odd.o": (b"z", 0),
    }


def test_map_members_lists_included_members_only() -> None:
    link_map = """Archive member included to satisfy reference by file (symbol)

/x/libcompat.a(exit.o)
                              m.o (_exit)
/x/libc.a(csv.o)              /x/libcompat.a(exit.o) (csv)

Discarded input sections

/x/libc.a(other.o)
"""
    assert map_members(link_map) == [
        ("/x/libcompat.a", "exit.o"),
        ("/x/libc.a", "csv.o"),
    ]


def test_fits_rounds_base_and_window_to_clicks() -> None:
    assert fits(6 * CLICK_BYTES, 2 * CLICK_BYTES)
    assert not fits(6 * CLICK_BYTES + 1, 2 * CLICK_BYTES)


def test_pack_largest_first_into_first_fit() -> None:
    overlays = pack([item("a", 3), item("b", 6), item("c", 4), item("d", 1)], 7)
    assert [[part.name for part in overlay] for overlay in overlays] == [
        ["b", "d"],
        ["c", "a"],
    ]


def test_plan_keeps_small_objects_in_base() -> None:
    fixed = [item("crt0", 2000)]
    movable = [item("small", 100, 1), item("big", 30000, 1), item("huge", 40000, 1)]
    layout = plan(fixed, movable)
    assert [part.name for part in layout.base] == ["crt0", "small"]
    assert [[part.name for part in overlay] for overlay in layout.overlays] == [
        ["huge"],
        ["big"],
    ]


def test_plan_counts_stubs_for_overlay_globals() -> None:
    window = 5 * CLICK_BYTES
    fixed = [item("crt0", 65536 - window - 10)]
    movable = [item("big", window, 2)]
    with pytest.raises(OverlayError):
        plan(fixed, movable)
    fixed = [item("crt0", 65536 - window - 2 * STUB_BYTES)]
    assert plan(fixed, movable).overlays == [movable]


def test_plan_needs_at_most_max_overlays() -> None:
    movable = [item(f"o{n}", 40000) for n in range(MAX_OVERLAYS + 1)]
    with pytest.raises(OverlayError):
        plan([], movable)


def test_plan_without_overlays() -> None:
    assert plan([item("crt0", 10)], [item("m", 10)]) == Layout(
        [item("crt0", 10), item("m", 10)], []
    )


def test_check_executable_overlay_window() -> None:
    header = words(OVERLAY_MAGIC, 0o135100, 0, 0, 0, 0, 0, 1, 0o36500)
    assert check_executable(header) == (0o135100, 0o36500)


def test_check_executable_without_overlays() -> None:
    assert check_executable(words(SPLIT_MAGIC, 100, 0, 0, 0, 0, 0, 1)) == (100, 0)


def test_split_link_command_leaves_compiler_options() -> None:
    assert split_link_command(["-Os", "-o", "dash", "a.o", "-lm", "b/c.o"]) == (
        Path("dash"),
        ["a.o", "b/c.o"],
        ["-Os", "-lm"],
    )


def test_split_link_command_needs_output() -> None:
    with pytest.raises(OverlayError):
        split_link_command(["a.o"])
