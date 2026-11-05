# pdp11-aout cross toolchain for 2.11BSD: plan

Goal: build `hello.c` with a current GCC and binutils, link it against the
native 2.11BSD `crt0.o` and `libc.a`, and run it under apout and then on a
2.11BSD guest.

## Ground rules

- Everything stays under `~/src/gcc-pdp11`. Nothing goes on PATH.
- No searches outside this directory and paths named by the user.
- The downloaded kit stays pristine. Boot and modify a working copy only.
- Where BFD mishandles native 2.11BSD objects, diagnose with objdump and nm
  and report before patching anything.
- Real hardware (`pdp1153`, `pdp1183`, telnet) is off limits unless the user
  asks for it.

## Layout

| Path       | Contents                                          |
|------------|---------------------------------------------------|
| `dl/`      | Downloaded tarballs, signatures, and the disk kit |
| `src/`     | Unpacked binutils and GCC, cloned apout           |
| `build/`   | Out-of-tree build directories                     |
| `tools/`   | Install prefix for the cross toolchain            |
| `sysroot/` | `lib/crt0.o`, `lib/libc.a`, `usr/include/`        |
| `images/`  | Working copy of the 2.11BSD disk and SIMH config  |
| `test/`    | `hello.c` and build outputs                       |

## Inputs

| Item     | Choice                                     | Source                                                |
|----------|--------------------------------------------|-------------------------------------------------------|
| binutils | 2.47                                       | ftp.gnu.org, GPG signature good                       |
| GCC      | 16.2.0                                     | GNU mirror, GPG signature good                        |
| GCC deps | GMP, MPFR, MPC, ISL in the GCC source tree | `contrib/download_prerequisites`, checksums good      |
| apout    | `DoctorWkt/Apout` commit `e469976`         | GitHub source archive                                 |
| 2.11BSD  | w11 `211bsd_rpset.tgz` (RP06, 2019)        | `retro11.de/data/oc_w11/oskits/`, patch level unknown |
| SIMH     | Undecided: open-simh or `simh` 3.8.1-6.3   | Not installed on this host                            |

SHA-256:

- `211bsd_rpset.tgz`:
  `91737bebeb6c3c909b3b09b94741bf5b6d3042976902100d3a7d60511eb2f6f7`
- `Apout-HEAD.tar.gz`:
  `489bc06dbb31163b5123033bebc0c071047194fddcbb37303d8e721a8961b6e3`

Fallback image source: the user's image build scripts.

## Steps

1. Fetch and verify sources and the kit. Record the kit's SHA-256.
2. Build and install binutils with `--target=pdp11-aout --prefix=tools`.
3. Build and install GCC with `--target=pdp11-aout --prefix=tools
   --enable-languages=c --without-headers`, plus whatever options are needed
   to disable target libraries that cannot build without headers.
4. Boot a working copy of the image on SIMH. Record the patch level.
5. Pull `/lib/crt0.o`, `/lib/libc.a`, and `/usr/include` into `sysroot/`.
6. Inspect the native objects with `pdp11-aout-objdump` and `pdp11-aout-nm`.
   Stop and report any BFD problems before patching.
7. Copy `libc.a` and run `pdp11-aout-ranlib` on the copy. Keep the original.
8. Build apout.
9. Compile and link `hello.c` against the native `crt0.o` and `libc.a` as
   0410 (shared text).
10. Link as 0411 (separate I and D) with `ld -z`/`--imagic`. Confirm the magic
    number in the output.
11. Run each binary under apout first.
12. Transfer each binary to the SIMH guest and run it there.

## Open questions and risks

- GNU as and native 2.11BSD objects may differ in symbol conventions, such as
  leading underscores, and in calling conventions, so GCC output may not link
  or run correctly against the native libc.
- The 2.11BSD `a.out` format and archive symbol table may differ from what BFD
  expects. Step 7 assumes the native archive index needs rebuilding, and step 6
  is where any such problems should show up. Not yet verified.
- apout's 2.11BSD support is documented as still under construction. apout
  identifies 2.11BSD binaries by a second magic word from `crt0`.
- Whether the chosen SIMH boots this kit is unverified.
- `makeinfo` and `gawk` are not installed. Builds use `MAKEINFO=true` and mawk.
- `git` rewrites GitHub HTTPS URLs to SSH on this host, so GitHub sources are
  fetched as archives with `curl`.

## Status

- [x] Step 1: sources and kit fetched and verified.
- [x] Step 2: binutils installed. `ld` supports `-z`/`--imagic`.
- [x] Step 3: GCC installed.
- [x] Steps 4-5: guest is patch level 447. Sysroot pulled, `sum` values match.
- [x] Steps 6-7: inspected. `ranlib` copy is at `sysroot/cross/libc.a`.
- [x] Step 8: apout built, 2.11BSD emulation enabled.
- [x] Steps 9-10: `hello.0410` and `hello.0411` link with the expected magic.
- [x] Step 11: both print `hello, world` and exit 0 under apout.
- [x] Step 12: both print `hello, world` and exit 0 on the SIMH guest.
- [x] `build.sh`: passes all stages from a clean root in 5m39s on 8 cores, with
      the GNU tarballs and kit reused and apout and GCC prerequisites fetched.
      The GNU and kit download paths were not exercised by that run.

## Usage

- `./build.sh` runs every stage not yet completed.
- `./build.sh STAGE...` always runs the named stages.
- `PDP11_ROOT` sets the output directory.
- Requires `pdp11` from the `simh` package.
- Checks: `shellcheck build.sh`, `uv run ruff format`, `uv run ruff check`,
  `uv run mypy`, `uv run pytest`.

## Findings

- BFD bug, patched by `patches/binutils-2.47-pdp11-local-relocs.patch`:
  `pdp11_aout_swap_reloc_in` (`bfd/pdp11.c`) took the index of a local
  relocation from its symbol bits, which are 0, so local relocations against
  text, data, and bss became `*ABS*`.
  - Effect without the patch: `objdump -r` shows `*ABS*`. `objcopy` writes them
    back as `abs` and exits 0. Round-tripping `libc.a` and `crt0.o` changes
    relocations in 89 of 347 objects, and hello linked from the result fails.
  - Effect with the patch: 0 of 347 objects have changed relocations, and hello
    linked from the round-tripped objects runs as 0410 and 0411.
  - `ld` output for hello and `as` output for a test file are byte-identical
    with and without the patch.
- Other `objcopy` differences on native objects, not patched:
  - Filename symbols (type 037) and register symbols (type 024) are written as
    absolute (type 01). 101 filename symbols in `libc.a` are affected.
  - 46 objects whose relocations are all zero have them dropped, with `a_flag`
    set to 1. Native `ld` handling of these is untested.
- `pdp11-aout-ranlib` on `libc.a`: same 673 index entries and member order.
  19 bytes differ, all in the `__.SYMDEF` member header (offsets 25-51).
- BFD reads the native `crt0.o`, `libc.a` members, and archive index without
  errors.
- libgcc's `__main` needs `atexit`, which the native libc lacks. `test/main_stub.c`
  supplies an empty `__main`.
- The native `stdio.h` does not declare `printf`, and native headers need
  `-std=gnu89` because they are not prototyped.
- Default `tar ch` of `usr/include` follows symlinks into the kernel tree, so
  `sysroot/usr/include` also holds kernel sources, and `usr/include/lonex` is a
  dangling symlink on the guest.
- `fsck -p` cannot check `/usr` without a scratch file. Use
  `fsck -t /tmp/fsck.scr /dev/rxp0e`.

## Real hardware: pdp1183

- 2.11BSD patch level 457, locally built kernel. Files are in
  `/usr/ch/tmp-2026-11-03`.
- `crt0.o` is identical to the sysroot (sum 42896). `libc.a` differs: 233412
  bytes, sum 49700, against 233788 bytes, sum 10297.
- GCC `hello.0410` and `hello.0411`, linked against the patch level 447 sysroot,
  print `hello, world` and exit 0. Guest `sum` values match the host.
- Native `cc` `hello` builds as 0407, 0410 (`-n`), and 0411 (`-i`) print
  `hello, world` and exit 0, on the machine and under apout.
- Assembly is in `test/pdp1183/`: `native.plain.s`, `native.opt.s`, `gcc.O1.s`.

| `hello` code generation | Native `cc -O`             | GCC `-O1`                    |
|-------------------------|----------------------------|------------------------------|
| Entry                   | `jsr r5,csv`               | `setd`, `seti`, `___main`    |
| Argument                | `mov $L4,(sp)`             | `mov $LC_0,-(sp)`, then pop  |
| Call                    | `jsr pc,*$_printf`         | `jsr pc,_printf`             |
| Return                  | `clr r0`, `jmp cret`       | `clr r0`, `rts pc`           |

- Text size: native 0410 3136 bytes, GCC 0410 3086 bytes. Data 328 and bss 40 in
  both. The native 0407 build is 3078 bytes, 58 less than native 0410. Cause not
  investigated.
- Native `.s` output has no `setd` or `seti` in `main`. GCC's `seti` is an
  added floating-point instruction, which matters on a machine with no FPU.
- `build.sh` stage `run_hardware` uploads and runs hello on both machines, using
  `scripts/remote.py`. Needs `PDP11_PASSWORD`.

## Real hardware: pdp1153

- Same patch level, `crt0.o`, and `libc.a` sums as `pdp1183`. Files are in
  `/usr/ch/tmp-2026-11-03`.
- GCC `hello.0410` and `hello.0411` print `hello, world` and exit 0. Guest `sum`
  values match the host.
- Native `.s` files and binaries are byte-identical to those from `pdp1183`.

## Patch level 457 libc

- `sysroot-457/lib` holds `crt0.o` and `libc.a` from `pdp1183`. `sysroot-457/cross`
  holds the `ranlib` copy of `libc.a`. No headers were pulled.
- Same 346 member names as patch level 447. `crt0.o` is identical.
- `objcopy` round trip with the patched BFD: 0 of 347 objects have changed
  relocations.
- GCC hello linked against it prints `hello, world` and exits 0 under apout and on
  both machines, as 0410 and 0411. Built in `build/457`, installed on the machines
  as `gcc457.hello.0410` and `gcc457.hello.0411`.
- `build.sh` builds this with stages `sysroot_457` and `hello_457`, as
  `hello457.0410` and `hello457.0411`.

## ABI test

Sources: `test/abi/` and `test/math/`. Each ABI file is built by both compilers,
giving four pairings of `abi_main.c` and `abi_lib.c`. Native objects come from
`cc -O -c` on `pdp1183` and link against the patch level 457 libc. GCC uses
`-std=gnu89` at `-O0`, `-O1`, `-O2`, and `-Os`. `test/math/` is GCC only.

Results with the GCC patches, on `pdp1183`, as 0410 and 0411. SIMH gives the same
result for the `-O1` 0410 builds and the native baseline.

| Binary                              | Result                                 |
|-------------------------------------|----------------------------------------|
| Native, native (native `ld`)        | Pass                                   |
| Native, native (GNU `ld`)           | Pass                                   |
| GCC, GCC at all four levels         | Pass                                   |
| GCC main, native library            | Struct return tests fail, others pass  |
| Native main, GCC library            | Bus error at struct return, after the struct argument tests pass |
| `math` at all four levels           | Pass                                   |

apout is not a valid reference for these tests. It fails `lmod`, `uldiv`, and
`dregs-value` on native code that passes on the 11/83, and `atof` aborts the host
process.

Stages `abi_hardware` and `abi_guest` exit nonzero because of struct return,
listed under open items below.

## GCC 16.2.0 bugs, fixed

In `patches/`, applied by stage `gcc`. All files are in `gcc/config/pdp11/`.
libgcc must be rebuilt after a compiler change. `make all-target-libgcc` does not
rebuild it on its own. Stage `gcc` builds from scratch.

- `gcc-16.2.0-01-pdp11-mulhisi3.patch`: the input was tied to the low half of the
  32-bit pair, such as `r3`, but `mul` was emitted on the even register, such as
  `r2`, so the multiplicand was whatever `r2` held. `long` multiply gave wrong
  results at all four levels.
- `gcc-16.2.0-02-pdp11-multiword-compare.patch`: `cmp hi; bne L; cmp lo; L: blt`
  applied a signed branch to the low-word comparison. 8 of 14 comparisons in a
  directed test were wrong at `-O1`, and libgcc's `___udivmodsi4` gave wrong
  `long` divide and modulo results, such as `70000000/1000` = 127. `cmpdi` had
  the same bug, and its length estimate was also too short.
- `gcc-16.2.0-03-pdp11-ac0-default.patch`: GCC returned floating-point values
  through a hidden pointer by default, and native code returns them in `fr0`.
  `-mac0` is now the default, and `-mno-ac0` still overrides it.
- `gcc-16.2.0-04-pdp11-load-base-register.patch`: a multiword load could overwrite
  its own address register, as in `mov (r0),r0` then `mov 02(r0),r1`, at `-O0` and
  `-O1`. The word that overwrites the address register is now loaded last.
- `gcc-16.2.0-05-pdp11-right-shift.patch`: right shifts were expressed as `ashift`
  with a negative count, which is undefined in RTL, so optimizers removed valid
  code, as in `20120615-1`. A variable logical right shift by 0 lost bit 0. Byte
  logical shifts went left, and byte arithmetic shifts zero-extended. Right shifts
  now use `ashiftrt` and `lshiftrt`.
- `gcc-16.2.0-06-single-bit-test-word-order.patch`, in `gcc/expr.cc`: a single bit
  test of a multiword value used a bit number that ignored word order, so
  `!(x & 2)` on a `long` tested bit 17.
- `gcc-16.2.0-07-pdp11-rotate.patch`: rotates used `ashc` with a positive count on
  an odd register, which is a left shift, not a rotate. All rotates now go right.
- `gcc-16.2.0-08-multiword-bit-field-order.patch`, in `gcc/expmed.cc`: run-time
  access to bit-fields wider than a word used a word order that disagreed with
  static initializers. Store and extract agreed with each other, so round trips
  passed. A whole 32-bit or 64-bit value at a byte boundary, such as a packed
  `long`, keeps ordinary value layout.
- `gcc-16.2.0-09-pdp11-bswapsi.patch`: `bswapsi2` had its `mov` operands reversed,
  so it wrote to its source and returned whatever the destination held.
- `gcc-16.2.0-10-pdp11-multiword-compare-autoinc.patch`: `cbranch` and `cmpsi`
  accepted a multiword auto-increment operand that later failed its constraints,
  an internal compiler error in `pr126405`. Such an operand would also be unsafe,
  because a multiword compare can stop after one word.

## GCC 16.2.0 open items

- A bit-field of exactly 32 or 64 bits at a byte boundary: a static initializer
  writes it low bits first, and run-time access uses value layout, so they
  disagree. Round trips work. This predates the patches. Not patched.
- Struct return differs from native and is not patched. Native returns a pointer
  to a static struct in `r0`. GCC passes a hidden pointer as the first argument.
  `-fpcc-struct-return` generates the same code. Do not return structs by value
  between GCC and native code. Struct arguments are compatible.

## GCC torture tests

- `gcc.c-torture/execute` runs through DejaGnu on `pdp1183`, using board
  `test/dejagnu/pdp11-2bsd.exp`. `scripts/testserver.py` holds one FTP and one
  telnet session open.
- Run: `PDP11_PASSWORD=... ./build.sh torture`. `PDP11_TORTURE_TESTS` selects
  tests, such as `execute.exp=20000*`. `PDP11_TORTURE_LEVEL` sets the level, with
  `O1` as the default.
- Rate: about 2 seconds per test.
- Results: `build/torture-<level>.sum` and `.log`.
- All five patches, 1692 tests, on `pdp1183`:

| Level | Ran and passed | Failed at run time | Failed to compile | Minutes |
|-------|----------------|--------------------|-------------------|---------|
| `-O0` | 1503           | 31                 | 42                | 70      |
| `-O1` | 1508           | 27                 | 40                | 72      |
| `-O2` | 1507           | 29                 | 40                | 72      |
| `-Os` | 1509           | 28                 | 40                | 72      |

- The table includes three false failures per run. `tcsh` on the machine closes
  the session after about 300 commands, with or without history, and the test
  server reported that as a timeout. A loop of a trivial program reproduced it
  with no compiler involved, on the same schedule. Under `/bin/sh`, 700 iterations
  ran with no dropped session. Which resource `tcsh` exhausts is not established.
- `scripts/testserver.py` now runs tests under `/bin/sh`, and reruns a test once
  if the session closes. The table above predates this.
- `-O1` on `pdp1153` otherwise matches `pdp1183` test for test: 1508 ran and
  passed, 27 failed at run time, 40 failed to compile. Results are in
  `build/results-pdp1153` and `build/results-pdp1183`.
- `arith-rand-ll` and `920501-6` time out at every level and alone. Not yet known
  whether they hang or need more than 120 seconds.
- Failures only at `-O0`: `20100805-1`, `960116-1`, `alias-1`, `bf64-1`,
  `conversion`, `divmod-1`, `pr79043`. Compile failures only at `-O0`:
  `20030626-1`, `20030626-2`, `960327-1`, `pr61725`.
- Failures only with optimization: `20010122-1`, `pr17377`, `pr40057`, and at
  `-O2` and `-Os` only, `pr61306-1`, `pr61306-2`. Not diagnosed.
- Failures at all levels, not diagnosed: `20010904-1`, `20010904-2`, `20020226-1`,
  `20020508-1`, `20020619-1`, `991118-1`, `bitfld-3`, `bitfld-5`, `pr35456`,
  `pr39228`, `pr90025`.
- Open GCC bug: `pr126405` and `pr126405-2` fail with an internal compiler error
  at `-O1`, `-O2`, and `-Os`, from `cmpsi` with a post-increment operand. Both pass
  at `-O0`.
- The eight `printf` family failures check the return value of `printf`.
- Status 998 means the program ran past 120 seconds and was interrupted. Status
  999 means it could not be transferred or started.
- `tcsh` 6.00.00 on these machines is not usable for long sessions. See the
  results below.
- Checked with programs that call `abort`, call `exit(3)`, and loop forever. All
  three are reported as failures, and the session recovers.

## Modern C headers

Decision: not picolibc for this. Not started.
