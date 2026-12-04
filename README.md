# gcc-pdp11

`pdp11-aout` cross toolchain for 2.11BSD: binutils 2.47 and GCC 16.2.0 (C only),
16-bit `int`. Programs link the native patch level 500 `crt0.o` and `libc.a`, plus
`libcompat.a` (C23 headers and missing or broken libc functions) and an overlay
linker for programs over 64K of text.

- 19 GCC patches (`docs/gcc.md`): wrong code in `long` multiply, multiword compare,
  shifts, rotates, bit-fields, `bswap`, float return in `fr0`, and more. Plus `-mcsv`
  for overlay programs.
- 2 BFD patches (`docs/binutils.md`): local relocations and relocation words in
  native objects.
- Ports: `dash` 0.5.13.5 and `oksh` 7.9 (both overlaid, 0431), `kilo`.

## Test coverage

Real machines are an 11/83 (`pdp1183`) and 11/53 (`pdp1153`), 2.11BSD patch level
457. SIMH is Open SIMH, an 11/53, on the `pdp11_stuff` patch level 500 image.
"Machines" results are with the patch level 457 sysroot; SIMH and apout results are
with patch level 500.

| Test                                   | Where                    | Result                                          |
|----------------------------------------|--------------------------|-------------------------------------------------|
| `gcc.c-torture/execute`, 1692 files, `-O0` `-O1` `-O2` `-Os` | SIMH | `-Os`: 1549 pass, 6 fail at run time, 22 fail to compile, 0 ICEs |
| Same, at patch level 457               | Both machines, SIMH      | `-Os`: 1537 pass, 15 fail at run time, 25 fail to compile; machines and SIMH agree per test |
| Same, with `libcompat.a`               | SIMH                     | `-Os`: 1559 pass, 10 fail, 13 fail to compile; 3 need `/var/tmp`, the rest are target limits |
| Same, with `-mcsv`                     | SIMH                     | Identical to without                            |
| ABI: GCC and native `cc` objects, 4 pairings, 4 levels, 0410 and 0411 | Both machines, SIMH | Pass, except struct return between GCC and native |
| `libcompat.a` test, 4 levels, 0410 and 0411 | SIMH, both machines | Pass                                            |
| Overlays: cross-overlay `longjmp`, `bsearch`, function pointers | apout, SIMH, both machines | Pass                    |
| `dash` script and interactive job control | Both machines         | Pass                                            |
| `dash` on smoosh `tests/shell`         | SIMH                     | 144 of 186; no failure is a toolchain or compat bug |
| `oksh` script, emacs editing, job control | Both machines         | Pass                                            |
| `kilo` edit and reopen, 4 levels and 0410 | Both machines         | Pass                                            |
| hello, 0410 and 0411                   | apout, SIMH, both machines | Pass                                          |

Every failure is explained in `docs/torture.md`, `docs/abi.md`, and
`ports/dash/README.md`. CI (`.github/workflows/build.yml`) builds from scratch, runs
hello under apout and SIMH, and builds compat and the ports on each push.

## Build

```
./build.sh                  # default stages: toolchain, sysroot, image, hello
./build.sh STAGE...         # named stages, always run
```

Needs gcc, g++, make, curl, patch, xz, git, python3, and `uv`. Stage `simh` builds
the Open SIMH `pdp11` into `tools/simh`.
Output goes under `PDP11_ROOT` (default: the repo). Stage list and settings:
header of `build.sh`. Stages on real machines need `PDP11_USER`, `PDP11_PASSWORD`,
`PDP11_HOST`, and `PDP11_HOSTS`; `PDP11_REMOTE_DIR` defaults to `tmp-YYYY-MM-DD`.

| Stage                       | Result                                                     | Runs on        |
|-----------------------------|------------------------------------------------------------|----------------|
| `compat`                    | `libcompat.a`, `pdp11-2bsd-cc`, `pdp11-2bsd-ovld`          | Host           |
| `compat_test`               | Compat library test at four levels                         | Real machine   |
| `overlay_test`              | Overlay program test                                       | apout, machine |
| `kilo`, `kilo_test`         | `kilo` editor                                              | Host, machine  |
| `dash`, `dash_test`         | `dash` 0.5.13.5 with overlays                              | Host, machine  |
| `dash_smoosh`               | smoosh shell tests with `dash`                             | SIMH           |
| `oksh`, `oksh_test`         | `oksh` 7.9 with overlays, emacs editing                    | Host, machine  |
| `torture`, `torture_simh`   | `gcc.c-torture/execute`                                    | Machine, SIMH  |
| `abi_*`                     | Calls between GCC and native `cc` code                     | Machine, SIMH  |
| `run_hardware`              | hello                                                      | All `PDP11_HOSTS` |

## Use

```
tools/bin/pdp11-2bsd-cc -Os -o prog prog.c        # 0411; -Wl,-n for 0410
tools/bin/pdp11-2bsd-cc -Os -mcsv -c *.c
tools/bin/pdp11-2bsd-ovld -o big *.o              # 0431
```

## Limits

- Native F and D floating point: no IEEE, infinity, NaN, or signed zero.
- Struct return is incompatible with native `cc` code; compat wraps the four libc
  functions that return structs.
- At most about 300K of text, overlays, data, bss, and stack per process (`MAXMEM`).
- More in `docs/scope.md` and `docs/gcc.md`.

## Checks

The commands in `.github/workflows/checks.yml`: ruff, mypy `--strict`, pytest,
shellcheck, actionlint, ASCII only, and no AI attribution in commit messages.

## License

GPL-3.0-or-later. See `LICENSE`.
