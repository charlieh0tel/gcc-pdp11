# gcc-pdp11

A `pdp11-aout` cross toolchain for 2.11BSD: binutils 2.47 and GCC 16.2.0 (C
only), with patches, a modern C header and library layer, an overlay linker, and
ports of `kilo`, `dash`, and `oksh`. `int` stays 16 bits. Programs link against
the native 2.11BSD `crt0.o`, `libc.a`, and libgcc, and run on 11/83 and 11/53
hardware, SIMH, and apout.

## Contents

| Path       | Contents                                                          |
|------------|-------------------------------------------------------------------|
| `build.sh` | Settings, shared helpers, and the stage runner                    |
| `stages/`  | Toolchain, ABI, compat, and torture stages, sourced by `build.sh` |
| `patches/` | binutils, GCC, and apout patches                                  |
| `ports/`   | `kilo`, `dash`, and `oksh`: patches, stages, and test scripts     |
| `compat/`  | ISO and POSIX headers and `libcompat.a`                           |
| `scripts/` | Overlay linker, telnet and FTP helper, SIMH console helper        |
| `test/`    | C test programs, `harness/` test drivers, `unit/` pytest tests    |
| `docs/`    | Findings, patch descriptions, sizes, and test results             |

`build.sh` creates `dl/`, `src/`, `build/`, `tools/`, `sysroot/`, `sysroot-457/`,
and `images/`. Nothing is installed outside the repository.

## Requirements

- gcc, g++, make, curl, patch, python3, `uv`
- `pdp11` from the `simh` package (3.8.1)
- For most stages past `hello`: the patch level 457 `crt0.o`, `libc.a`, `libm.a`,
  and `/bin/ld`, from a directory or from a machine reachable by telnet and FTP,
  and the patch level 457 headers tar (see below).

## Build

```
./build.sh
```

With no arguments, `build.sh` runs the stages not yet completed: fetch, binutils,
GCC, apout, the 2.11BSD kit image, the patch level 447 sysroot, hello, and hello
under apout and SIMH. `./build.sh STAGE...` always runs the named stages.
`PDP11_ROOT` sets the output directory.

Stages that use a real machine run only when named. They read these, with no
defaults except `PDP11_REMOTE_DIR`:

| Variable           | Meaning                                                    |
|--------------------|------------------------------------------------------------|
| `PDP11_USER`       | Account                                                    |
| `PDP11_PASSWORD`   | Account password                                           |
| `PDP11_HOST`       | Machine for fetching, native compiles, and tests           |
| `PDP11_HOSTS`      | Machines that `run_hardware` uses                          |
| `PDP11_REMOTE_DIR` | Directory in the account's home (default `tmp-YYYY-MM-DD`) |

`env.shfrag` in the repository root is ignored by git, for local settings:
`. ./env.shfrag`. Keep the password out of it.

Stage `sysroot_457` gets `crt0.o`, `libc.a`, `libm.a`, and `/bin/ld` from patch
level 457 and checks their SHA-256: from `PDP11_457_DIR`, a directory holding the
four files, if set, or else from `PDP11_HOST`. It also needs
`dl/pl457/2.11BSD-pl457-usr-include.tar` (TUHS tape 457), which is not
downloaded. Stage `compat` and everything built on it need `sysroot_457`.

Main stages after that:

| Stage                       | Result                                                |
|-----------------------------|-------------------------------------------------------|
| `compat`                    | `libcompat.a`, `tools/bin/pdp11-2bsd-cc`, `tools/bin/pdp11-2bsd-ovld` |
| `compat_test`               | Library test at four levels on a real machine         |
| `overlay_test`              | Overlay program test under apout and on a machine     |
| `kilo`, `kilo_test`         | `kilo` editor                                         |
| `dash`, `dash_test`         | `dash` 0.5.13.5 with overlays                         |
| `dash_smoosh`               | smoosh shell tests with `dash` on SIMH                |
| `oksh`, `oksh_test`         | `oksh` 7.9 with overlays, emacs editing               |
| `torture`, `torture_simh`   | `gcc.c-torture/execute` on a machine or on SIMH       |
| `abi_*`                     | Calls between GCC and native `cc` code                |

## Using the compiler

```
tools/bin/pdp11-2bsd-cc -Os -o prog prog.c
tools/bin/pdp11-2bsd-cc -Os -mcsv -c *.c
tools/bin/pdp11-2bsd-ovld -o big *.o
```

`pdp11-2bsd-cc` uses C23, the compat headers, and links 0411 (`-Wl,-n` for 0410).
`pdp11-2bsd-ovld` takes the same link command and writes an overlay program
(0431); compile every object of such a program with `-mcsv`.

## Limits

- No IEEE floating point: native F and D formats, no infinity, NaN, or signed zero.
- Struct return is not compatible with native `cc` code.
- A process holds at most about 300K of text, overlays, data, bss, and stack
  (kernel `MAXMEM`).
- Details and open items: `docs/` and `ports/*/README.md`.

## Checks

```
shellcheck -x build.sh
uv run ruff format
uv run ruff check
uv run mypy --strict
! git grep -n 'type: ignore' -- '*.py'
uv run pytest
```

`pyproject.toml` also sets mypy to strict. `.github/workflows/checks.yml` runs the
same checks on GitHub. It does not build
the toolchain or run any stage.

## License

GPL-3.0-or-later. See `LICENSE`.
