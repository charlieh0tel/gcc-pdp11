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
- On real hardware (`pdp1153`, `pdp1183`), work stays in
  `/usr/ch/tmp-2026-11-03` and is read-only elsewhere. Never boot, shut down, or
  fsck them.

## Layout

| Path       | Contents                                          |
|------------|---------------------------------------------------|
| `dl/`      | Downloaded tarballs, signatures, and the disk kit |
| `src/`     | Unpacked binutils and GCC, cloned apout           |
| `build/`   | Build directories and test outputs                |
| `tools/`   | Install prefix for the cross toolchain            |
| `sysroot/` | `lib/crt0.o`, `lib/libc.a`, `usr/include/`        |
| `images/`  | Working copy of the 2.11BSD disk and SIMH config  |
| `test/`    | Test sources and drivers                          |

## Inputs

| Item     | Choice                                     | Source                                                |
|----------|--------------------------------------------|-------------------------------------------------------|
| binutils | 2.47                                       | ftp.gnu.org, GPG signature good                       |
| GCC      | 16.2.0                                     | GNU mirror, GPG signature good                        |
| GCC deps | GMP, MPFR, MPC, ISL in the GCC source tree | `contrib/download_prerequisites`, checksums good      |
| apout    | `DoctorWkt/Apout` commit `e469976`         | GitHub source archive                                 |
| 2.11BSD  | w11 `211bsd_rpset.tgz` (RP06, 2019)        | `retro11.de/data/oc_w11/oskits/`, patch level unknown |
| SIMH     | `simh` 3.8.1-6.3                           | Debian package                                        |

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
- Checks: `shellcheck -x build.sh`, `uv run ruff format`, `uv run ruff check`,
  `uv run mypy`, `uv run pytest`.

## Findings

- BFD bug, patched by `patches/binutils/pdp11-local-relocs.patch`:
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
- BFD dropped the relocation words of an object file whose relocations are all
  zero and set `a_flag` to 1. Native `ld` rejects such a file with "No
  relocation bits". `patches/binutils/pdp11-object-relocs.patch` writes
  them for every object file. Executables are unchanged.
- `pdp11-aout-ranlib` on `libc.a`: same 673 index entries and member order.
  19 bytes differ, all in the `__.SYMDEF` member header (offsets 25-51).
- GNU `ld` with the native `libc.a` order: a program with `sprintf` and `exit`
  pulled the empty `_cleanup` in `fakcu.o`, then the real one in `findiop.o`, because
  `doprnt.o` follows both. `index_libc` in `build.sh` moves every member after
  `fakcu.o` to just before `strout.o`. Every libc symbol, alone and with `_printf`,
  `_sprintf`, `_atof`, or `fltused`, then links with `crt0.o`, except `_monitor` and
  `_monstartup`, whose objects both define `mcount` and `moncontrol`.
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
- Stage `sysroot_457` copies the four native files from `PDP11_457_DIR` if set, or
  else fetches them from `PDP11_HOST`, and checks their SHA-256 either way.

## ABI test

Sources: `test/abi/` and `test/math/`. Each ABI file is built by both compilers,
giving four pairings of `abi_main.c` and `abi_lib.c`. Native objects come from
`cc -O -c` on `pdp1183` and link against the patch level 457 libc. GCC uses
`-std=gnu89` at `-O0`, `-O1`, `-O2`, and `-Os`. `test/math/` is GCC only.

Results with all 16 GCC patches, as 0410 and 0411. `pdp1183` and `pdp1153` give the
same result, each with native objects it compiled.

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

In `patches/gcc/`, applied by stage `gcc`. All files are in `gcc/config/pdp11/`.
libgcc must be rebuilt after a compiler change. `make all-target-libgcc` does not
rebuild it on its own. Stage `gcc` builds from scratch.

- `patches/gcc/01-pdp11-mulhisi3.patch`: the input was tied to the low half of the
  32-bit pair, such as `r3`, but `mul` was emitted on the even register, such as
  `r2`, so the multiplicand was whatever `r2` held. `long` multiply gave wrong
  results at all four levels.
- `patches/gcc/02-pdp11-multiword-compare.patch`: `cmp hi; bne L; cmp lo; L: blt`
  applied a signed branch to the low-word comparison. 8 of 14 comparisons in a
  directed test were wrong at `-O1`, and libgcc's `___udivmodsi4` gave wrong
  `long` divide and modulo results, such as `70000000/1000` = 127. `cmpdi` had
  the same bug, and its length estimate was also too short.
- `patches/gcc/03-pdp11-ac0-default.patch`: GCC returned floating-point values
  through a hidden pointer by default, and native code returns them in `fr0`.
  `-mac0` is now the default, and `-mno-ac0` still overrides it.
- `patches/gcc/04-pdp11-load-base-register.patch`: a multiword load could overwrite
  its own address register, as in `mov (r0),r0` then `mov 02(r0),r1`, at `-O0` and
  `-O1`. The word that overwrites the address register is now loaded last.
- `patches/gcc/05-pdp11-right-shift.patch`: right shifts were expressed as `ashift`
  with a negative count, which is undefined in RTL, so optimizers removed valid
  code, as in `20120615-1`. A variable logical right shift by 0 lost bit 0. Byte
  logical shifts went left, and byte arithmetic shifts zero-extended. Right shifts
  now use `ashiftrt` and `lshiftrt`.
- `patches/gcc/06-single-bit-test-word-order.patch`, in `gcc/expr.cc`: a single bit
  test of a multiword value used a bit number that ignored word order, so
  `!(x & 2)` on a `long` tested bit 17.
- `patches/gcc/07-pdp11-rotate.patch`: rotates used `ashc` with a positive count on
  an odd register, which is a left shift, not a rotate. All rotates now go right.
- `patches/gcc/08-multiword-bit-field-order.patch`, in `gcc/expmed.cc`: run-time
  access to bit-fields wider than a word used a word order that disagreed with
  static initializers. Store and extract agreed with each other, so round trips
  passed. A whole 32-bit or 64-bit value at a byte boundary, such as a packed
  `long`, keeps ordinary value layout.
- `patches/gcc/09-pdp11-bswapsi.patch`: `bswapsi2` had its `mov` operands reversed,
  so it wrote to its source and returned whatever the destination held.
- `patches/gcc/10-pdp11-multiword-compare-autoinc.patch`: `cbranch` and `cmpsi`
  accepted a multiword auto-increment operand that later failed its constraints,
  an internal compiler error in `pr126405`. Such an operand would also be unsafe,
  because a multiword compare can stop after one word.
- `patches/gcc/11-pdp11-return-address.patch`: `__builtin_return_address(0)` read
  `2(sp)` in a function with no frame pointer. It now reads just below the
  arguments.
- `patches/gcc/12-pdp11-libgcc-bit-operations.patch`: libgcc lacked `__ffshi2`,
  `__clzhi2`, `__ctzhi2`, `__clrsbhi2`, `__popcounthi2`, and `__parityhi2`, which GCC
  calls for 16-bit `int`.
- `patches/gcc/13-pdp11-round-float-in-register.patch`: a conversion from `double`
  to `float` between registers emitted nothing, so `(float)d` and a returned `float`
  kept double precision and compared unequal to the same value in memory. It now
  goes through the stack with `stcdf` and `ldcfd`.
- `patches/gcc/14-pdp11-fltused.patch`: native `cc` emits `.globl fltused` in a file
  that uses floating point, which pulls `fltpr.o` from libc. GCC did not, so `%f`,
  `%e`, and `%g` printed `?`. A file with a floating point operand in a function now
  emits it. A program using floating point with `-nostdlib` must define `fltused`.
  Text of a program printing doubles: GCC 4124 bytes, native 4126. Programs with no
  floating point are unchanged.
- `patches/gcc/15-pdp11-float-evaluation-method.patch`: `FLT_EVAL_METHOD` is now 1,
  as the unit stays in double mode. Float expressions evaluate in double, and only
  assignments, casts, and returns round. In a test file, this is 130 bytes of text
  against 148 with rounding after each operation. `920710-1` now fails: it needs
  `16777217L` to be rounded to `float` in a comparison, which this method does not do.
- `patches/gcc/16-pdp11-float-registers-call-used.patch`: all floating point
  registers are now call used. Native code saves none, and native libc and libm
  overwrite `fr1` and up (`modf`, `atof`, `ldiv`, `sin`, `exp`). A value held in
  `fr4` across such a call was lost at `-O2` and `-Os`. Test: `test_float_across_call`
  in `test/math/`.
- `patches/gcc/17-pdp11-outer-return-address.patch`: `__builtin_return_address` with
  a count above 0 returns 0. It used to follow the frame pointer chain, which is
  right only for a caller that saves no registers other than `r5`. Code without the
  builtin is unchanged at every level (`test/abi`, `test/math`, `test/compat`).
- `patches/gcc/18-pdp11-csv.patch`: new option `-mcsv`, for overlay programs.
  Functions start with `jsr r5,csv` and end with `jmp cret`, the native frame:
  `r5` points at the saved `r5`, with the overlay number, `r4`, `r3`, and `r2` below
  it, then the locals. `r5` is always the frame pointer. Without `-mcsv`, the
  assembly of `test/abi` and `test/math` at four levels and of
  `gcc.c-torture/execute` at `-O1`, `-O2`, and `-Os` (4414 files) is byte-identical.
  Text of the `dash` objects at `-Os`: 51568 bytes with `-mcsv`, 51770 without.
- `patches/gcc/19-pdp11-di-memory-operands.patch`: a `long long` add or subtract of two
  memory operands into a register was an internal error at `-O1` and `-Os` with a
  frame pointer ("unable to find a register to spill"). The result takes `r0` to `r3`,
  `r5` is the frame pointer, and the two operands' base registers leave none. Before
  register allocation, two memory operands are now allowed only when the result is
  the first. Test: `ll_expression` in `test/math/`. Of 1697 files in
  `gcc.c-torture/execute`, `test/abi`, and `test/math`, the assembly of 3 to 5
  changes at `-O1`, `-O2`, and `-Os`. On SIMH, every torture test gives the same
  result as before at all four levels and at `-Os -mcsv`. libgcc code is unchanged.

## GCC 16.2.0 open items

- A bit-field of exactly 32 or 64 bits at a byte boundary: a static initializer
  writes it low bits first, and run-time access uses value layout, so they
  disagree. Round trips work. This predates the patches. Not patched.
- Struct return differs from native and is not patched. Native returns a pointer
  to a static struct in `r0`. GCC passes a hidden pointer as the first argument.
  `-fpcc-struct-return` generates the same code. Do not return structs by value
  between GCC and native code. Struct arguments are compatible.

## GCC torture tests

- `gcc.c-torture/execute` runs through DejaGnu, using board
  `test/dejagnu/pdp11-2bsd.exp`. Both stages use `build/gcc/gcc/xgcc` and share
  `build/gcc/gcc/testsuite`, so run one at a time in a build directory.
- Stage `torture`: `PDP11_PASSWORD=... ./build.sh torture`, on `PDP11_HOST`.
  `test/harness/testserver.py` holds one FTP and one telnet session open, and tests run
  under `/bin/sh`. Results: `build/torture-<level>.sum` and `.log`.
- Stage `torture_simh`: `./build.sh torture_simh`, with `test/harness/simhserver.py` and
  `test/harness/simh-torture.ini`, on a scratch copy of the patch level 447 kit image in
  `build/torture-simh`. Programs link against the patch level 457 libc. Programs
  reach the guest on a second disk, because simh 3.8.1 aborts when attaching
  Ethernet. Results: `build/torture-simh-<level>.sum` and `.log`.
- `PDP11_TORTURE_TESTS` selects tests, such as `execute.exp=20000*`.
  `PDP11_TORTURE_LEVEL` sets the level, with `O1` as the default.
- Status 998 means the program ran past 600 seconds and was stopped. Status 999
  means it could not be transferred or started.
- Results with the first 16 patches, clean rebuild. On SIMH, all 17 patches give
  the same result for every test. Of 1692 test files, 117 report unsupported.
  `pdp1183`, `pdp1153`, and SIMH on an 11/83 model give the same result for every
  test at every level. Minutes are for both machines running at once:

| Level | Ran and passed | Failed at run time | Failed to compile | Internal errors | `.sum` pass/fail/unresolved | Minutes, hardware |
|-------|----------------|--------------------|-------------------|-----------------|-----------------------------|-------------------|
| `-O0` | 1533           | 18                 | 25                | 0               | 3084/43/25                  | 85 to 87          |
| `-O1` | 1535           | 15                 | 25                | 0               | 3085/40/25                  | 86 to 89          |
| `-O2` | 1536           | 15                 | 25                | 0               | 3087/40/25                  | 78 to 79          |
| `-Os` | 1537           | 15                 | 25                | 0               | 3089/40/25                  | 79 to 80          |

- SIMH takes 12 minutes per level.
- `PDP11_TORTURE_CSV=1` compiles the tests with `-mcsv`. On SIMH with all 18
  patches, `-O0`, `-O1`, `-O2`, and `-Os` give the same result for every test as
  without it.
- `PDP11_TORTURE_COMPAT=1` uses the headers and library from stage `compat`. Results
  on SIMH with all 17 patches:

| Level | Ran and passed | Failed at run time | Failed to compile | Internal errors | `.sum` pass/fail/unresolved |
|-------|----------------|--------------------|-------------------|-----------------|-----------------------------|
| `-O0` | 1558           | 10                 | 13                | 0               | 3126/23/13                  |
| `-O1` | 1560           | 7                  | 13                | 0               | 3127/20/13                  |
| `-O2` | 1561           | 7                  | 13                | 0               | 3129/20/13                  |
| `-Os` | 1562           | 7                  | 13                | 0               | 3131/20/13                  |

- Failures with compat are all target limits:
  - At run time, all levels: `pr35456`, `pr39228`, `pr44683` (signed zero or
    infinity), `20010904-1`, `20010904-2` (alignment above 2), `20020619-1` (`long`
    layout), `920710-1` (`FLT_EVAL_METHOD` 1).
  - At run time, `-O0` only: `alias-1`, `pr79043`, `divmod-1`, as without compat.
  - At compile time: `scalar_storage_order` and alignment above 2, as without compat,
    plus `stkalign` (alignment above 2) and `pr117432` (one-argument `va_start`, which
    needs C23; the board sets `-std=gnu17`).
- With `-nostdinc` and the native headers ahead of GCC's, native `USHRT_MAX` is
  `65535`, which is `long` with 16-bit `int`, so `USHRT_MAX + 1U` is 65536 and
  `doloop-2` fails. The torture stages put GCC's headers first, and it passes.
- Failures at run time, all levels:
  - Native `printf` returns 0: `fprintf-1`, `fprintf-chk-1`, `printf-1`,
    `printf-chk-1`, `vfprintf-1`, `vfprintf-chk-1`, `vprintf-1`, `vprintf-chk-1`,
    `pr79327`.
  - The test needs a format or layout the target lacks: `pr35456` (signed zero),
    `pr39228` (infinity), `20010904-1` and `20010904-2` (alignment above 2),
    `20020619-1` (accepts only big-endian or little-endian `long`).
  - `FLT_EVAL_METHOD` 1: `920710-1`.
- Failures at run time, `-O0` only: `alias-1` and `pr79043` store a 4-byte `float`
  through a pointer to a 2-byte `int`, which overwrites the next variable, `ptr`.
  `divmod-1` depends on `-32768 / -1`, which overflows.
- Compile failures, all levels:
  - `uint64_t` or `stdint.h`: `20120111-1`, `pr103209`, `pr123625`.
  - `scalar_storage_order`: `20230630-2`, `20230630-4`, `pr86659-1`, `pr86659-2`,
    `pr87623`.
  - Alignment above 2: `pr122000`, `pr68532`, `pr77718`, `pr91597`, `pr92904`,
    `struct-cpy-1`.
  - Native headers: `930513-1`, `pr41463`, `pr58831`, `stkalign`, `strcmp-1`,
    `strlen-1`, `strncmp-1`, `pr117432`.
  - Missing library functions: `991112-1` (`isprint`), `pr44683` (`copysign`),
    `pr78622` (`snprintf`).
- `-msoft-float` makes `cc1` recurse until it crashes. Not supported here.
- `tcsh` 6.00.00 on these machines closes a session after about 300 commands,
  which is why tests run under `/bin/sh`. Which resource it exhausts is not
  established.

## Overlays

2.11BSD overlay programs (a.out 0431) have a base and up to 15 overlays of text,
each overlay mapped in turn into one window. Data, bss, and the stack still share
one 64K space.

- Layout: the base and the window each start on an 8K boundary, so the base rounded
  up to 8K plus the largest overlay rounded up to 8K must be at most 64K.
- Size limit: the kernel's `MAXMEM` (`sys/h/param.h`, `(300*16)` clicks; boot message
  `user mem = 307200`) caps text, all overlays, data, bss, and stack together at about
  300K, or `exec` fails with `ENOMEM`. Tested on `pdp1183`: 291328 bytes of text with
  390 of data runs; 267264 of text with 40390 of data does not. `bash` 5.3 with
  `--enable-minimal-config` links (12 overlays) but needs about 366K, so it is not built.
- Runtime, from native libc `csv.o`: the native `ld` puts a stub in the base for
  each global function of an overlay (`mov $function+4,r1; jsr r5,ovhndlrN`, 8 bytes).
  `ovhndlrN` maps overlay N with `emt 0` if needed and builds the `csv` frame,
  saving the caller's `__ovno`, then enters 4 bytes into the function. `cret`
  maps the caller's overlay again if its return address is above `_etext`.
- So every GCC function in an overlay program is compiled with `-mcsv`, including
  base functions, which may be called from one overlay and call another. Library
  members that never call a function pointer (libgcc, native libc, most of compat)
  need not be.
- A function pointer must hold the stub, not the function's address in its overlay,
  which is valid only while that overlay is mapped. GNU `as` relocates a function
  address taken in the function's own object, global or static, against the text
  segment, so the native `ld` gives the overlay address. `ovld.py` relocates each
  such address in a movable object against the function's symbol instead, so it gets
  the stub, and makes a static function so used global as `NAME.ovld.oN`. Native
  `cc` keeps the limit for static functions, signal handlers included.
- `scripts/ovld.py` links an overlay program. Stage `compat` writes the driver
  `tools/bin/pdp11-2bsd-ovld`, which takes a `pdp11-2bsd-cc` link command, so it can
  be a Makefile's `CCLD`. It links once with GNU `ld` to learn which library members
  the program needs. `crt0.o` and the members of the system archives (compat, native
  libc, libgcc: the driver names their directories with `--system-library`) go in the
  base. The objects and the members of the program's own archives are split into the
  base and overlays, and everything is linked as plain objects with the native `ld`
  under apout. Automatic layout: the smallest window that works; as many small objects
  as fit go in the base, and the rest are packed largest first. `--overlay FILE,FILE`
  and `--base FILE` choose by hand (a member is `ARCHIVE(MEMBER)`), and `--verbose`
  prints the layout. An object file is the smallest unit.
- The native `ld` puts an 8 byte stub in the base for each global function in an
  overlay. `ovld.py` makes local each global function of a movable object that no
  linked file refers to by name and whose address the object does not take, so it
  gets no stub. GNU `as` resolves calls within one object without the symbol, so this
  is safe. For `bash`, 265 of 1015 global functions need no stub.
- Native `ld`: `/bin/ld` from `pdp1183`, SHA-256
  `dcb80ac3fb3c685ee694127582ded989ccd1a7b47ec3c098786fb33504fe8f64`, fetched by stage
  `sysroot_457` into `sysroot-457/bin`. Under apout it needs `getdtablesize` to fit
  in 16 bits, so `ovld.py` lowers the open file limit to 64. Archives are avoided:
  native `ar` and `ld` do not read GNU `ar` long names, and plain objects give the
  native `ld` the same members GNU `ld` chose.
- `ovld.py` fails if GNU `ld` dies (collect2 reports `terminated with signal`), since
  its map may then list only some members.
- apout is patched (`patches/apout/max-args.patch`) to take up to 1024 arguments, for
  native `ld` commands that name hundreds of objects. Unpatched, it keeps 200 and writes
  past its table.
- Stage `overlay_test` builds `test/overlay` with `overlay_a.c` and `overlay_b.c` in
  their own overlays, and checks a `longjmp` into the other overlay, `bsearch`
  calling into the other overlay, and calls through pointers to overlay functions,
  including a static function and one whose address is taken in its own file, called
  from the other overlay.
  Passes under apout and on `pdp1183` and `pdp1153`. With the compat `setjmp` and
  `bsearch` from before overlay support, it hangs under apout.

## Scope decisions

- Goal: port modern C programs to 2.11BSD. `int` stays 16 bits.
- No IEEE floating point. Programs use the native F and D formats.
- No soft float and no 11/23: 2.11BSD needs split I and D, and `/README` does not
  expect that to change.
- GCC programs link native system archives. Programs mixing native and GCC user
  objects are not supported. Struct-returning native functions (`inet_makeaddr`,
  `dbm_fetch`, `dbm_firstkey`, `dbm_nextkey`) get wrappers.
- User space is not rebuilt with GCC.
- Native libc is not rebuilt with GCC. Text of the 153 C members that compile
  unchanged: native 38726 bytes, GCC `-Os` 40338 (+4.2%), `-O1` 44118 (+13.9%), `-O2`
  47106 (+21.6%). Assembly members and `ns/` are not counted. 15 more members do not
  compile: at least `gen/qsort.c` declares a function `static` after an implicit use.
  Source: `/usr/src/lib/libc` on `pdp1183`.

## Modern C headers

`compat/include` has ISO and POSIX headers, and `compat/lib` has the add-on library
`libcompat.a`. Stage `compat` builds them after `sysroot_457`, and writes the driver
`tools/bin/pdp11-2bsd-cc`. C23 is the default, and all headers are prototyped. The
driver links 0411, or 0410 with `-Wl,-n`, in the order
`crt0.o objects -lcompat -lc -lgcc -lc -lcompat`. Not picolibc.

- Stage `compat` also writes `tools/lib/gcc/pdp11-aout/16.2.0/specs`, which gives a
  plain `pdp11-aout-gcc` the same headers, startup file, and libraries, so no program
  gets native `setjmp` and `longjmp` by accident. With `-nostdinc`, the command line
  sets all of these, as stages `hello`, `abi`, and `torture` without
  `PDP11_TORTURE_COMPAT` do. `xgcc` in the build tree reads the same file.

- Search order: `compat/include`, GCC's headers, then the patch level 457 headers.
  GCC's `stddef.h`, `stdarg.h`, `stdbool.h`, and `float.h` are used as they are.
- Native header problems the shims handle:
  - `sys/types.h`: `size_t` is `unsigned int`, and GCC's is `short unsigned int`.
  - `sys/ioctl.h`: `('x'<<8)` needs K&R substitution inside a character constant.
    Under ISO C, every request would use group `x`.
  - `sys/param.h`: `machine/machparam.h` redefines the `limits.h` names with the
    minimums positive or unsigned (`INT_MIN` is `0x8000`) and `ULONG_MAX` as
    `0x7fffffff`.
  - `limits.h`: `USHRT_MAX` is decimal, so it has type `long`.
  - `stdint.h`: no 64-bit, least, or fast types, and no limits.
  - `ctype.h`: `toupper` and `tolower` change any character.
  - `signal.h`: handlers are `int (*)()`, which C23 reads as taking no arguments.
  - `sys/wait.h`: status macros take a `union wait`.
  - `sys/stddef.h`: defines the guard of GCC's `stddef.h`, so `size_t` went missing after
    `sys/param.h`.
  - `sys/stat.h`: no `S_ISLNK`, `S_ISFIFO`, or `S_ISSOCK`. `sys/resource.h`: no `rlim_t`.
    `sys/times.h`: does not include `time_t`. `errno.h`: no `EILSEQ`, which maps to `EINVAL`.
  - No prototypes: `sigsetmask`, `sigblock`, `sigpause`, `wait3`, `getrlimit`, `times`,
    `htonl`, `htons`, `ntohl`, `ntohs`, `pselect`, `getdtablesize`, `tzset`,
    `siginterrupt`, `seteuid`, `setegid`, `setgroups`, `nice`. The `pselect` mask has the native `sigset_t` type,
    `unsigned long`, because native `sys/types.h` includes `sys/select.h` before
    `signal.h` defines `sigset_t`.
  - No `socklen_t` (now `int`, which the native socket calls take), no
    `WIFCONTINUED` (always 0: the kernel never reports a continued child), no
    `WCOREDUMP` (now bit `0200` of the status), and no
    `_POSIX_VERSION` (now `198808L` in `unistd.h`).
  - `sys/ioctl.h`: `ECHO`, `NOFLSH`, and `TOSTOP` are `sgtty` flags with other values
    than in `termios.h`. `termios.h` keeps its values in either include order.
  - `sys/time.h`: defines `struct timespec`, so `time.h` includes it rather than
    defining it again, which C before C23 rejects.
- Added or replaced in `libcompat.a`:
  - Replaced: the `printf` family, which returns a count and handles `%lld`, `%zu`,
    `%td`, and `%jd`. `exit`, with `atexit`. `fopen`, `freopen`, and `fdopen`, because
    native code ignores `+` after `b`. `strcmp`, `strncmp`, `memcmp`, and `memchr`,
    because native code compares signed bytes. GCC folds constant calls as unsigned.
    `setjmp` and `longjmp`, because native `longjmp` restores `r2` to `r4` by walking `csv`
    frames, and GCC code faults or gets wrong values. `longjmp` also maps the overlay
    that called `setjmp`, from `__ovno` saved in word 8 of the `jmp_buf`. `getpgrp`
    takes no argument. `unsetenv` returns 0, or -1 with `EINVAL` for a bad name.
    `getgroups` returns the count for a size of 0.
    `malloc`, `calloc`, `realloc`, and `free`, wrapped with names from `stdlib.h`,
    because native `free(NULL)` and `realloc(NULL, n)` corrupt the allocator, and
    `malloc(0)` returns null. Native libc members still call the native functions.
  - Added: `snprintf`, `vsnprintf`, `asprintf`, `vasprintf`, `getline`, `getdelim`,
    `strtod`, `strtoll`, `strtoull`, `atoll`, `div`, `ldiv`, `lldiv`, `labs`, `llabs`,
    `bsearch`, `reallocarray`, `putenv`, `fgetpos`, `fsetpos`, `remove`, `raise`,
    `getcwd`, `sysconf`, `basename`, `dirname`, `stpcpy`, `strlcpy`, `strlcat`, `strnlen`, `strndup`,
    `strtok_r`, `strcoll`, `strxfrm`, `fmod`, `trunc`, `round`, `copysign`, `clock`,
    `difftime`, `mktime`, `clock_gettime`, `nanosleep`, `setlocale`, `localeconv`, and
    function forms of the `ctype.h` and `stdio.h` macros. `stpncpy`, `strsignal`,
    `setpgid`, `tcgetpgrp`, `tcsetpgrp`, `sigsetjmp`, and `siglongjmp`. For the C locale,
    `mbrtowc`, `mbrlen`, `mbsinit`, `mbsrtowcs`, `wcrtomb`, `wcschr`, `wcslen`, `wcwidth`,
    `wctype`, `iswctype`, and the `isw` functions.
  - Wrappers for struct return: `dbm_fetch`, `dbm_firstkey`, `dbm_nextkey`,
    `inet_makeaddr`.
  - `termios.h` over `TIOCGETP`, `TIOCSETP`, `TIOCSETN`, `TIOCGETC`, and `TIOCSETC`.
- Limits: `VMIN` and `VTIME` are stored, and `read` ignores them. `copysign` sees no
  negative zero, which the format lacks. Not provided: `vscanf`, `vfscanf`, `vsscanf`,
  other wide character functions, `getopt_long`, `realpath`, and `float` math such as
  `sqrtf`.
- `bsearch` is built with `-mcsv` (`COMPAT_CSV_MEMBERS` in `build.sh`): it returns to
  its caller after calling a function pointer, so in an overlay program it must restore
  the caller's overlay.
- Floating point output: a program referencing `fltused` pulls `fltfmt.o`. Others
  pull `nofltfmt.o`, which prints `?`, as native does. `COMPAT_MEMBERS` in `build.sh`
  sets the required archive order. `vfmt.c` must not use floating point.
- Text of a program calling `printf` once: 4776 bytes, against 3086 with native
  `printf`. `vfmt.o` and `vfprintf.o` are 2596 bytes of that. Native `doprnt.o`,
  `strout.o`, and `printf.o` are 994. `vfmt.c` divides by bytes so that it does not
  link libgcc 32-bit division.
- Stage `compat_test`: `test/compat/compat_test.c` at `-O0`, `-O1`, `-O2`, and `-Os`, as
  0410 and 0411, on `PDP11_HOST`. Passes on `pdp1183` and `pdp1153`.
- Stage `kilo` builds the `kilo` editor at commit `323d93b` with
  `ports/kilo/kilo.patch`. Stage `kilo_test` runs `test/harness/kilotest.py`, which
  creates and reopens a file through telnet at each level, and as 0410. The patch waits
  500 ms for the byte after `ESC` with `select`, because `read` ignores `VTIME`, and at
  100 ms a loaded 11/83 splits arrow keys. It also enters raw mode before asking the
  terminal for its size. `ws_col` is 0 unless set with `stty`, and the reply must not
  wait for a newline.
- `kilo` at `-Os`, patched: text 19588 bytes, data 2626, bss 188.
- Stage `dash` builds `dash` 0.5.13.5 with `ports/dash/dash.patch` and
  `ports/dash/dash.h`, compiled with `-Os -mcsv` and linked with overlays by
  `pdp11-2bsd-ovld` as 0431: base text 47744 bytes, overlay window 15680 (`expand.o` and
  `parser.o`), a second overlay of 5840 (`jobs.o`), data 10806, bss 198. Stage
  `dash_test` runs `ports/dash/dash_test.sh` and an interactive session on a real
  machine, which checks `jobs`, `fg`, control-Z, `bg`, and `kill %1`. Passes on
  `pdp1183` and `pdp1153`. Removed: `ulimit`, `~user`, mail checks, and fractions in
  `times`. Arithmetic is `long`, not 64 bits. The patch still lets
  `-DNO_PRINTF_BUILTIN` drop the `printf` builtin. With it, and without `-mcsv` and
  overlays, text is 64888 bytes.
- Stage `dash_smoosh` runs the smoosh shell tests (`tests/shell`, 186 tests) with
  `dash` on SIMH, with `test/harness/smoosh.py`. Suite: github.com/mgree/smoosh commit
  `cc67dbe6a4953e51431997eac025b5e3f46c3d2d`, tarball SHA-256
  `3c666e8b986491728095232db41920d0f2b2d04bfa935b94077357a6755a20e0`. Only its
  `tests` directory is unpacked, into `src/smoosh`; its `util/*.c` helpers are built
  for the guest. Each test runs as in the suite's `shell_tests.sh`: empty directory,
  `TEST_SHELL` and `TEST_UTIL` exported, stdin `/dev/null`, under
  `ports/dash/timeout.c` (30 s, own process group, no controlling terminal), as user
  `ch` (uid 100, gid 10, as on `pdp1183`), which replaces `test` in the scratch
  image's `/etc/master.passwd`; `/sbin/mkpasswd -p` rebuilds `/etc/passwd`. A test
  passes if its status matches `.ec` (default 0) and stdout and stderr match `.out`
  and `.err` where present. Files go both ways in tars on the transfer disk.
  Results: `build/dash-smoosh/summary.txt`, each test's `.out`, `.err`, `.ec`, and a
  `.diff` per failure. One run takes under a minute.
- `dash_smoosh` result: 144 of 186 pass. No failure is a `dash` or compat bug. Of the
  42 failures:
  - Upstream `dash` behavior (same on host `dash` 0.5.12, or a feature `dash` lacks), 31:
    status 2, not 1, for errors in special builtins and expansions
    (`builtin.command.nospecial`, `builtin.dot.nonexistent`, `builtin.exec.badredir`,
    `builtin.readonly.assign.noninteractive`, `builtin.special.redir.error`,
    `builtin.unset`, `semantics.error.noninteractive`,
    `semantics.noninteractive.expansion.exit`, `semantics.redir.close`); no `source`
    (`builtin.source.nonexistent`, `.earlyexit`, `.setvar`); no `set -o
    nonlexicalctrl` or `set -h` (`builtin.break.nonlexical`,
    `builtin.continue.nonlexical`, `semantics.-h.nonposix`); no `history`
    (`builtin.history.nonposix`); traps and subshells (`builtin.trap.chained`,
    `.exitcode`, `.subshell.false.exit`, `.subshell.loud`, `.subshell.loud2`,
    `.subshell.true.ec1`, `.supershell`, `semantics.return.trap`,
    `semantics.subshell.break`); `builtin.dot.break`; `builtin.jobs` (no command
    text in non-interactive `jobs`); `builtin.times.ioerror` (status 1);
    `semantics.interactive.expansion.exit`; `semantics.var.dashu` (no error for
    unset names in arithmetic); `builtin.dot.path` (`.` takes the first file in `PATH`,
    even when it is not readable).
  - Build cuts, 2: `--disable-fnmatch`, so no `[.x.]` or `[=x=]`
    (`semantics.pattern.hyphen`, `semantics.pattern.rightbracket`).
  - 2.11BSD environment, 7: no `head -n` (`benchmark.fact5`, `benchmark.while`; their
    `times` parsing also expects fractions); no `date +%s` (`builtin.kill.jobs`,
    `sh.monitor.bg`, `sh.monitor.fg`); no `mkfifo`
    (`builtin.exec.modernish.mkfifo.loop`); `dash` runs a script
    with no `#!` with `/bin/sh`, the Bourne shell, which has no `echo` builtin
    (`semantics.simple.link`).
  - Harness, 2: tests have no controlling terminal, so `dash -i` adds `can't access
    tty; job control turned off` to stderr (`sh.interactive.ps1`, `sh.ps1.override`).
  - Stderr files match smoosh's messages, not `dash`'s `script: line:` prefix, so
    most tests with `.err` fail on stderr as well.
- After a run, `umount /usr` reports the device busy. The image is a scratch copy, and
  the results tar is checked by BSD `sum`.
- Stage `oksh` builds `oksh` 7.9 (github.com/ibara/oksh release tarball, SHA-256
  `51b2d92515950c959dbf24f6fc33336db8c0526c2a50fee4ca598a18a6114a49`) with
  `ports/oksh/oksh.patch`, compiled with `-Os -mcsv -DSMALL` and emacs editing
  only, linked with overlays by `pdp11-2bsd-ovld` as 0431: base text 48256 bytes, 8
  overlays, window 16320, data 18696, bss 2576, 187672 in all. `configure` runs a test
  program, so it runs with `--no-thanks`, and `ports/oksh/pconfig.h` replaces
  the `pconfig.h` it writes. Shell arithmetic is 64 bits.
- The `oksh` patch: variable attributes (`tbl.flag`) go up to bit 24, so they, the
  `typeset` arguments, and `builtin_flag` are `long`. `LINE` is 512, not 4096: the
  editing buffers took 22K of data. `ulimit` has the six limits 2.11BSD has. A login
  shell cannot `suspend`: there is no `getpgid` or `getsid` to check for an orphaned
  process group. The default `PATH` is fixed, with no `confstr`. vi editing is left
  out. The Makefile links with `CCLD`.
- Stage `oksh_test` runs `ports/oksh/oksh_test.sh` and `test/harness/okshtest.py` on a real
  machine: emacs editing, history recall, `jobs`, `fg`, control-Z, `bg`, and
  `kill %1`. Passes on `pdp1183` and `pdp1153`.
- `dash` generates its signal names with a tool run on the host. It must read native
  signal numbers: Linux `SIGUSR1` is 10, which is `SIGBUS` here.
- Patch level 457 headers: `dl/pl457/2.11BSD-pl457-usr-include.tar`, SHA-256
  `4fad8ade1b95494e7ac37b706d1470938faf77cd3221b29f9a9363183a8ad0ee`, from TUHS
  tape 457. All 253 `.h` files reachable through its `usr/include` match `pdp1183`
  by BSD `sum`. Against patch level 447, only `sys/mount.h` differs. Not fetched by
  `build.sh`: put the tar in `dl/pl457/`. Stage `sysroot_457` checks it and unpacks it
  into `sysroot-457`.
