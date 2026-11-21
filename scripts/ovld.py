"""Link a 2.11BSD overlay program (a.out 0431) with the native ld under apout.

ovld.py --cc CC --apout APOUT --ld LD [OPTION...] CC_LINK_ARGUMENT...
    The rest of the command line is a link command for CC, pdp11-aout-gcc or a
    driver that wraps it, so ovld.py can stand in for it as a Makefile's CCLD:
    -o OUTPUT, the object files (ending in .o), and other arguments, which go to
    CC. CC first links the objects with GNU ld, only to learn which library
    members the program needs. Every
    object, and every member, must have been compiled with -mcsv, except members
    that never call a function pointer (libgcc, libc, and most of compat).

    The startup file and the members of archives in a --system-library DIR
    (repeatable) go in the base. The objects and the members of other archives
    are split into the base and up to MAX_OVERLAYS overlays: as many small ones
    as fit go in the base, and the rest are packed largest first into overlays.
    --overlay FILE,FILE... (repeatable) names an overlay's objects instead, and
    --base FILE keeps an object in the base; a member is named ARCHIVE(MEMBER).
    --verbose prints the layout. Then LD, the native ld, links them all as plain
    objects under APOUT, with no archives.

    LD puts an entry stub in the base for each global function in an overlay.
    GNU as relocates a function address taken in the function's own object
    against the text segment, which would bypass the stub, so in each movable
    object these become relocations against the function's symbol, and a
    static function so used is made global as NAME.ovld.oN. A global function
    of a movable object that no linked file refers to by name needs no stub, so
    it is made local.

    The base and the overlay window each start on an 8K boundary of the 64K text
    space, so the base, rounded up to 8K, plus the largest overlay, rounded up to
    8K, must fit in 64K. Data, bss, and the stack share their own 64K.
"""

import argparse
import os
import re
import resource
import subprocess
import sys
import tempfile
from collections.abc import Iterable, Sequence
from dataclasses import dataclass, field
from pathlib import Path

WORD_BYTES = 2
HEADER_WORDS = 8
HEADER_BYTES = HEADER_WORDS * WORD_BYTES
# Header word indexes.
MAGIC, TEXT, DATA, BSS, SYMS, ENTRY, UNUSED, FLAG = range(HEADER_WORDS)
OBJECT_MAGIC = 0o407
OVERLAY_MAGIC = 0o431
SPLIT_MAGIC = 0o411
# In an overlay executable, the header is followed by max_ovl and NOVL sizes.
NOVL = 15
MAX_OVERLAYS = NOVL
FLAG_RELOCATION_STRIPPED = 1
SYMBOL_BYTES = 8
# n_type values.
N_TYPE_MASK = 0o37
N_UNDF = 0o0
N_TEXT = 0o2
N_EXT = 0o40
# Byte offsets in a symbol: string offset (a long), type, overlay, value.
SYMBOL_TYPE = 4
SYMBOL_VALUE = 6
# The string table starts with its own length, a long.
STRING_TABLE_LENGTH_BYTES = 4
# A relocation word for each text and data word: pc-relative flag, segment
# type, and for an external relocation the symbol index.
RELOCATION_PC_RELATIVE = 0o1
RELOCATION_TYPE_MASK = 0o16
RELOCATION_TEXT = 0o2
RELOCATION_EXTERNAL = 0o10
RELOCATION_INDEX_SHIFT = 4
# Appended to a static function's name when it is made global for a stub.
POINTER_NAME_SUFFIX = ".ovld."
# The native ld puts an 8 byte entry stub in the base for each global text
# symbol of an overlay: mov $function+4, r1; jsr r5, ovhndlrN.
STUB_BYTES = 8
CLICK_BYTES = 8192
ADDRESS_SPACE_BYTES = 65536
ARCHIVE_MAGIC = b"!<arch>\n"
ARCHIVE_HEADER_BYTES = 60
# Field slices of an archive member header.
ARCHIVE_NAME = slice(0, 16)
ARCHIVE_DATE = slice(16, 28)
ARCHIVE_SIZE = slice(48, 58)
# GNU ar keeps names longer than 15 characters in this member, as /OFFSET.
GNU_NAME_TABLES = (b"//", b"ARFILENAMES/")
# The native ld sizes its tables by getdtablesize, which must fit in 16 bits.
NATIVE_FILE_LIMIT = 64
# The most arguments the patched apout takes, counting the program.
NATIVE_ARGUMENT_LIMIT = 1024
LINK_TIMEOUT_SECONDS = 600
# Lines in the GNU ld map naming an included member, as ARCHIVE(MEMBER), maybe
# followed by the file that needed it.
MAP_MEMBER = re.compile(r"^(\S+\.a)\(([^)]+)\)(?:\s|$)")
MAP_MEMBERS_START = "Archive member included"
MAP_MEMBERS_END = "Discarded input sections"
# What collect2 prints when GNU ld dies, maybe after writing part of the map.
GNU_LD_CRASH = "terminated with signal"


class OverlayError(Exception):
    """The program cannot be linked into overlays."""


def word(data: bytes, index: int) -> int:
    """Return the little-endian word at word index."""
    offset = index * WORD_BYTES
    return int.from_bytes(data[offset : offset + WORD_BYTES], "little")


def word_at(data: bytes, offset: int) -> int:
    """Return the little-endian word at a byte offset."""
    return int.from_bytes(data[offset : offset + WORD_BYTES], "little")


def long_word(data: bytes, offset: int) -> int:
    """Return the PDP-11 long at offset: the high word first."""
    high = int.from_bytes(data[offset : offset + WORD_BYTES], "little")
    low = int.from_bytes(data[offset + WORD_BYTES : offset + 2 * WORD_BYTES], "little")
    return high << 16 | low


def long_bytes(value: int) -> bytes:
    """Return a PDP-11 long: the high word first."""
    return (value >> 16).to_bytes(WORD_BYTES, "little") + (value & 0xFFFF).to_bytes(
        WORD_BYTES, "little"
    )


def round_up(value: int, unit: int) -> int:
    return -(-value // unit) * unit


@dataclass
class ObjectFile:
    """An a.out object file's sizes, global text symbols, and undefined names."""

    name: str
    text: int
    data: int
    globals: list[str] = field(default_factory=list)
    undefined: list[str] = field(default_factory=list)
    # Functions whose address the object itself takes, through their stubs.
    pointers: list[str] = field(default_factory=list)


def symbol_table(name: str, data: bytes) -> tuple[int, int]:
    """Return the offsets of an a.out 0407 object's symbols and strings."""
    if len(data) < HEADER_BYTES or word(data, MAGIC) != OBJECT_MAGIC:
        raise OverlayError(f"{name}: not an a.out object file")
    text, size = word(data, TEXT), word(data, DATA)
    relocations = 0 if word(data, FLAG) & FLAG_RELOCATION_STRIPPED else text + size
    start = HEADER_BYTES + text + size + relocations
    return start, start + word(data, SYMS)


def symbols(name: str, data: bytes) -> Iterable[tuple[int, int, str]]:
    """Yield each symbol of an a.out 0407 object as (offset, type, name)."""
    start, strings = symbol_table(name, data)
    for offset in range(start, strings, SYMBOL_BYTES):
        name_start = strings + long_word(data, offset)
        symbol = data[name_start : data.index(b"\0", name_start)].decode("ascii")
        yield offset, data[offset + SYMBOL_TYPE], symbol


def relocations(data: bytes) -> Iterable[tuple[int, int]]:
    """Yield the offset of each text and data word and of its relocation word."""
    if word(data, FLAG) & FLAG_RELOCATION_STRIPPED:
        return
    size = word(data, TEXT) + word(data, DATA)
    for offset in range(HEADER_BYTES, HEADER_BYTES + size, WORD_BYTES):
        yield offset, offset + size


def parse_object(name: str, data: bytes) -> ObjectFile:
    """Read an a.out 0407 object's header and its global symbols."""
    names = []
    undefined = []
    kinds = []
    for _, kind, symbol in symbols(name, data):
        kinds.append((kind, symbol))
        if kind == N_EXT | N_TEXT:
            names.append(symbol)
        elif kind == N_EXT | N_UNDF:
            undefined.append(symbol)
    pointers = set()
    for _, relocation_offset in relocations(data):
        relocation = word_at(data, relocation_offset)
        if relocation & RELOCATION_TYPE_MASK == RELOCATION_EXTERNAL:
            kind, symbol = kinds[relocation >> RELOCATION_INDEX_SHIFT]
            if kind == N_EXT | N_TEXT:
                pointers.add(symbol)
    return ObjectFile(
        name, word(data, TEXT), word(data, DATA), names, undefined, sorted(pointers)
    )


def localize(name: str, data: bytes, names: set[str]) -> bytes:
    """Return an object with the named global text symbols made local."""
    result = bytearray(data)
    for offset, kind, symbol in symbols(name, data):
        if kind == N_EXT | N_TEXT and symbol in names:
            result[offset + SYMBOL_TYPE] = N_TEXT
    return bytes(result)


def stub_pointers(name: str, data: bytes, suffix: str) -> bytes:
    """Return an object whose function addresses go through overlay stubs.

    GNU as relocates the address of a function in the same object against the
    text segment, not the symbol, so the native ld would give the function's
    address in its overlay, valid only while that overlay is mapped. Each such
    relocation becomes an external one against the function's symbol, which
    the native ld points at the stub. A static function is made global first,
    under its name plus suffix, so that it gets a stub.
    """
    result = bytearray(data)
    strings = symbol_table(name, data)[1]
    # Index and offset of the function symbol at each text address, global first.
    functions: dict[int, tuple[int, int]] = {}
    for index, (offset, kind, _) in enumerate(symbols(name, data)):
        address = word_at(data, offset + SYMBOL_VALUE)
        if kind == N_EXT | N_TEXT or (kind == N_TEXT and address not in functions):
            functions[address] = (index, offset)
    targets = set()
    for content_offset, relocation_offset in relocations(data):
        relocation = word_at(data, relocation_offset)
        if relocation & (RELOCATION_PC_RELATIVE | RELOCATION_TYPE_MASK) != (
            RELOCATION_TEXT
        ):
            continue
        target = functions.get(word_at(data, content_offset))
        if target is None:
            continue
        index, offset = target
        external = index << RELOCATION_INDEX_SHIFT | RELOCATION_EXTERNAL
        result[relocation_offset : relocation_offset + WORD_BYTES] = external.to_bytes(
            WORD_BYTES, "little"
        )
        result[content_offset : content_offset + WORD_BYTES] = bytes(WORD_BYTES)
        targets.add(offset)
    added = bytearray()
    length = long_word(data, strings)
    for offset in sorted(targets):
        if data[offset + SYMBOL_TYPE] != N_TEXT:
            continue
        name_start = strings + long_word(data, offset)
        symbol = data[name_start : data.index(b"\0", name_start)]
        result[offset : offset + STRING_TABLE_LENGTH_BYTES] = long_bytes(
            length + len(added)
        )
        result[offset + SYMBOL_TYPE] = N_EXT | N_TEXT
        added += symbol + suffix.encode() + b"\0"
    if not added:
        return bytes(result)
    result[strings : strings + STRING_TABLE_LENGTH_BYTES] = long_bytes(
        length + len(added)
    )
    return bytes(result[: strings + length]) + bytes(added)


def archive_members(data: bytes) -> dict[str, tuple[bytes, int]]:
    """Return each member of an ar archive as name: (contents, date)."""
    if not data.startswith(ARCHIVE_MAGIC):
        raise OverlayError("not an ar archive")
    members: dict[str, tuple[bytes, int]] = {}
    long_names = b""
    offset = len(ARCHIVE_MAGIC)
    while offset + ARCHIVE_HEADER_BYTES <= len(data):
        header = data[offset : offset + ARCHIVE_HEADER_BYTES]
        raw_name = header[ARCHIVE_NAME].rstrip()
        size = int(header[ARCHIVE_SIZE])
        start = offset + ARCHIVE_HEADER_BYTES
        contents = data[start : start + size]
        offset = start + size + size % 2
        if raw_name in GNU_NAME_TABLES:
            long_names = contents
            continue
        if raw_name.startswith(b"/") and raw_name[1:].isdigit():
            name_start = int(raw_name[1:])
            raw_name = long_names[name_start : long_names.index(b"\n", name_start)]
        name = raw_name.rstrip(b"/").decode("ascii")
        members[name] = (contents, int(header[ARCHIVE_DATE]))
    return members


def map_members(link_map: str) -> list[tuple[str, str]]:
    """Return the (archive, member) pairs a GNU ld map says were included."""
    members = []
    listing = False
    for line in link_map.splitlines():
        if line.startswith(MAP_MEMBERS_START):
            listing = True
        elif line.startswith(MAP_MEMBERS_END):
            break
        elif listing and (match := MAP_MEMBER.match(line)):
            members.append((match[1], match[2]))
    return members


@dataclass
class Layout:
    """Objects in the base and in each overlay."""

    base: list[ObjectFile]
    overlays: list[list[ObjectFile]]


def stubs(objects: Iterable[ObjectFile]) -> int:
    return STUB_BYTES * sum(len(item.globals) for item in objects)


def fits(base_text: int, window: int) -> bool:
    """Tell whether a base and an overlay window fit the text space."""
    return round_up(base_text, CLICK_BYTES) + round_up(window, CLICK_BYTES) <= (
        ADDRESS_SPACE_BYTES
    )


def pack(objects: Sequence[ObjectFile], window: int) -> list[list[ObjectFile]]:
    """Pack objects into overlays of at most window bytes, largest first."""
    overlays: list[list[ObjectFile]] = []
    sizes: list[int] = []
    for item in sorted(objects, key=lambda item: (-item.text, item.name)):
        for index, size in enumerate(sizes):
            if size + item.text <= window:
                overlays[index].append(item)
                sizes[index] += item.text
                break
        else:
            overlays.append([item])
            sizes.append(item.text)
    return overlays


def plan(
    fixed: Sequence[ObjectFile],
    movable: Sequence[ObjectFile],
    margin: int = 0,
) -> Layout:
    """Choose a layout with the smallest overlay window that works.

    fixed objects stay in the base. margin is extra base text to allow for.
    """
    fixed_text = sum(item.text for item in fixed) + margin
    largest = max((item.text for item in movable), default=0)
    for window in range(
        round_up(largest, CLICK_BYTES), ADDRESS_SPACE_BYTES, CLICK_BYTES
    ):
        room = ADDRESS_SPACE_BYTES - window - fixed_text
        base: list[ObjectFile] = []
        rest = sorted(movable, key=lambda item: (item.text, item.name))
        # Each object moved to the base saves its stubs, so count them all first.
        room -= stubs(rest)
        while rest and rest[0].text - stubs(rest[:1]) <= room:
            room -= rest[0].text - stubs(rest[:1])
            base.append(rest.pop(0))
        if room < 0:
            continue
        overlays = pack(rest, window)
        if len(overlays) <= MAX_OVERLAYS:
            return Layout(list(fixed) + base, overlays)
    raise OverlayError("the program does not fit in the base and 15 overlays")


def check_executable(data: bytes) -> tuple[int, int]:
    """Return the base text and the overlay window of a native ld output."""
    magic = word(data, MAGIC)
    if magic == SPLIT_MAGIC:
        return word(data, TEXT), 0
    if magic != OVERLAY_MAGIC:
        raise OverlayError(f"native ld wrote magic {magic:o}")
    return word(data, TEXT), word(data, HEADER_WORDS)


def limit_files() -> None:
    resource.setrlimit(resource.RLIMIT_NOFILE, (NATIVE_FILE_LIMIT, NATIVE_FILE_LIMIT))


class Linker:
    """Files for one link, in a scratch root that apout presents as /."""

    def __init__(self, root: Path) -> None:
        self.root = root
        (root / "tmp").mkdir(parents=True)
        # Native names for each object, by host path or archive member.
        self.native_names: dict[str, str] = {}
        self.objects: dict[str, ObjectFile] = {}

    def add(self, key: str, data: bytes) -> ObjectFile:
        """Copy an object into the root under a short name, and parse it."""
        name = f"o{len(self.native_names)}.o"
        (self.root / "tmp" / name).write_bytes(data)
        self.native_names[key] = name
        self.objects[key] = parse_object(key, data)
        return self.objects[key]

    def rewrite(self, key: str, data: bytes) -> None:
        """Replace an object in the root and parse it again."""
        (self.root / "tmp" / self.native_names[key]).write_bytes(data)
        self.objects[key] = parse_object(key, data)

    def read(self, key: str) -> bytes:
        return (self.root / "tmp" / self.native_names[key]).read_bytes()

    def stub_pointers(self, keys: Iterable[str]) -> None:
        """Send the function addresses each object takes through stubs."""
        for key in keys:
            data = self.read(key)
            suffix = POINTER_NAME_SUFFIX + Path(self.native_names[key]).stem
            rewritten = stub_pointers(key, data, suffix)
            if rewritten != data:
                self.rewrite(key, rewritten)

    def localize_unreferenced(self, keys: Iterable[str]) -> None:
        """Make local the global text symbols no object refers to by name."""
        referenced = {name for item in self.objects.values() for name in item.undefined}
        for key in keys:
            item = self.objects[key]
            unreferenced = set(item.globals) - referenced - set(item.pointers)
            if unreferenced:
                self.rewrite(key, localize(key, self.read(key), unreferenced))

    def native(self, apout: Path, command: Sequence[str]) -> None:
        """Run a native command under apout in the scratch directory."""
        if len(command) > NATIVE_ARGUMENT_LIMIT:
            raise OverlayError(f"{len(command)} arguments are too many for apout")
        result = subprocess.run(
            [str(apout), *command],
            cwd=self.root / "tmp",
            env={**os.environ, "APOUT_ROOT": str(self.root)},
            preexec_fn=limit_files,
            capture_output=True,
            text=True,
            timeout=LINK_TIMEOUT_SECONDS,
            check=False,
        )
        if result.returncode != 0:
            raise OverlayError(
                f"native {command[0]} failed ({result.returncode}):\n"
                f"{result.stdout}{result.stderr}"
            )

    def run(self, apout: Path, ld: Path, layout: Layout, startup: str) -> bytes:
        """Run the native ld on a layout and return the executable."""
        names = [self.native_names[item.name] for item in layout.base]
        command = [str(ld), "-i", "-X", "-o", "a.out", self.native_names[startup]]
        command += [name for name in names if name != self.native_names[startup]]
        for overlay in layout.overlays:
            command += ["-Z"] + [self.native_names[item.name] for item in overlay]
        if layout.overlays:
            command.append("-Y")
        self.native(apout, command)
        return (self.root / "tmp" / "a.out").read_bytes()


def check_gnu_output(stderr: str, map_written: bool) -> None:
    """Fail unless GNU ld wrote a whole map and found every symbol."""
    if not map_written or GNU_LD_CRASH in stderr:
        raise OverlayError(f"GNU ld failed:\n{stderr}")
    if "undefined reference" in stderr:
        raise OverlayError(stderr)


def gnu_members(
    cc: str, objects: Sequence[Path], link_args: Sequence[str], scratch: Path
) -> tuple[str, list[tuple[str, str]]]:
    """Link with GNU ld and return its startup file and included members."""
    link_map = scratch / "gnu.map"
    command = [cc, "-o", str(scratch / "gnu.out"), *map(str, objects)]
    command += [*link_args, f"-Wl,-Map={link_map}", "-Wl,--noinhibit-exec", "-v"]
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    check_gnu_output(result.stderr, link_map.exists())
    # The startup file is the first object the driver passes to collect2.
    startup = next(
        (
            argument
            for line in result.stderr.splitlines()
            if "collect2" in line
            for argument in line.split()
            if argument.endswith("crt0.o")
        ),
        None,
    )
    if startup is None:
        raise OverlayError(f"no crt0.o in the link command:\n{result.stderr}")
    return startup, map_members(link_map.read_text())


def in_directories(path: str, directories: Sequence[Path]) -> bool:
    """Whether a file is directly in one of the directories."""
    return Path(path).resolve().parent in {item.resolve() for item in directories}


def parse_groups(groups: Sequence[str]) -> list[list[str]]:
    return [group.split(",") for group in groups]


def link(arguments: argparse.Namespace) -> Layout:
    objects = [Path(name) for name in arguments.objects]
    keys = [str(path) for path in objects]
    explicit = parse_groups(arguments.overlay)
    with tempfile.TemporaryDirectory() as scratch_name:
        scratch = Path(scratch_name)
        startup, members = gnu_members(
            arguments.cc, objects, arguments.link_args, scratch
        )
        linker = Linker(scratch / "root")
        fixed = [linker.add(startup, Path(startup).read_bytes())]
        archives: dict[str, dict[str, tuple[bytes, int]]] = {}
        for archive, member in members:
            if archive not in archives:
                archives[archive] = archive_members(Path(archive).read_bytes())
            key = f"{archive}({member})"
            item = linker.add(key, archives[archive][member][0])
            if in_directories(archive, arguments.system_library):
                fixed.append(item)
            else:
                keys.append(key)
        for path in objects:
            linker.add(str(path), path.read_bytes())
        unknown = {name for group in explicit for name in group} | set(arguments.base)
        if missing := unknown - set(keys):
            raise OverlayError(f"not among the objects: {' '.join(sorted(missing))}")
        linker.stub_pointers(keys)
        linker.localize_unreferenced(keys)
        fixed += [linker.objects[key] for key in arguments.base]
        movable = [linker.objects[key] for key in keys if key not in arguments.base]
        if explicit:
            grouped = {name for group in explicit for name in group}
            base = fixed + [linker.objects[key] for key in keys if key not in grouped]
            layout = Layout(
                base, [[linker.objects[key] for key in group] for group in explicit]
            )
        else:
            layout = plan(fixed, movable)
        executable = linker.run(arguments.apout, arguments.ld, layout, startup)
        base_text, window = check_executable(executable)
        if not explicit and not fits(base_text, window):
            # The base came out larger than planned: plan again with the excess.
            excess = base_text - sum(item.text for item in layout.base)
            excess -= stubs(item for overlay in layout.overlays for item in overlay)
            layout = plan(fixed, movable, max(excess, 0) + CLICK_BYTES // 2)
            executable = linker.run(arguments.apout, arguments.ld, layout, startup)
            base_text, window = check_executable(executable)
        if not fits(base_text, window):
            raise OverlayError(
                f"base text {base_text} and overlay window {window} exceed 64K"
            )
    arguments.output.write_bytes(executable)
    arguments.output.chmod(0o755)
    return layout


def split_link_command(words: Sequence[str]) -> tuple[Path, list[str], list[str]]:
    """Split a CC link command into its output, objects, and other arguments."""
    output = None
    objects: list[str] = []
    others: list[str] = []
    rest = iter(words)
    for item in rest:
        if item == "-o":
            output = Path(next(rest, ""))
        elif item.endswith(".o") and not item.startswith("-"):
            objects.append(item)
        else:
            others.append(item)
    if output is None or not objects:
        raise OverlayError("the link command needs -o OUTPUT and object files")
    return output, objects, others


def describe(layout: Layout) -> str:
    lines = [f"base: {sum(item.text for item in layout.base)} bytes of objects"]
    for number, overlay in enumerate(layout.overlays, 1):
        names = " ".join(Path(item.name).name for item in overlay)
        lines.append(
            f"overlay {number}: {sum(item.text for item in overlay)} bytes: {names}"
        )
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
        allow_abbrev=False,
    )
    parser.add_argument("--cc", required=True)
    parser.add_argument("--apout", type=Path, required=True)
    parser.add_argument("--ld", type=Path, required=True)
    parser.add_argument("--overlay", action="append", default=[])
    parser.add_argument("--base", action="append", default=[])
    parser.add_argument("--system-library", action="append", default=[], type=Path)
    parser.add_argument("--verbose", action="store_true")
    arguments, link_command = parser.parse_known_args()
    try:
        arguments.output, arguments.objects, arguments.link_args = split_link_command(
            link_command
        )
        layout = link(arguments)
    except OverlayError as error:
        sys.exit(f"ovld: {error}")
    if arguments.verbose:
        print(describe(layout))


if __name__ == "__main__":
    main()
