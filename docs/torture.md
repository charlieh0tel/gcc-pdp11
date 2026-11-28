# GCC torture tests

- `gcc.c-torture/execute` runs through DejaGnu, using board
  `test/dejagnu/pdp11-2bsd.exp`. Both stages use `build/gcc/gcc/xgcc` and share
  `build/gcc/gcc/testsuite`, so run one at a time in a build directory.
- Stage `torture`: `PDP11_PASSWORD=... ./build.sh torture`, on `PDP11_HOST`.
  `test/harness/testserver.py` holds one FTP and one telnet session open, and tests run
  under `/bin/sh`. Results: `build/torture-<level>.sum` and `.log`.
- Stage `torture_simh`: `./build.sh torture_simh`, with `test/harness/simhserver.py` and
  `test/harness/simh-scratch.ini`, on a scratch copy of the patch level 457 RA92 image
  in `build/torture-simh`. Programs link against the patch level 457 libc. Programs
  reach the guest on a second disk, because simh 3.8.1 aborts when attaching
  Ethernet. Results: `build/torture-simh-<level>.sum` and `.log`.
- `PDP11_TORTURE_TESTS` selects tests, such as `execute.exp=20000*`.
  `PDP11_TORTURE_LEVEL` sets the level, with `O1` as the default.
- Status 998 means the program ran past 600 seconds and was stopped. Status 999
  means it could not be transferred or started.
- Results with the first 16 patches, clean rebuild. On SIMH, all 17 patches give
  the same result for every test. Of 1692 test files, 117 report unsupported.
  `pdp1183`, `pdp1153`, and SIMH (11/53, patch level 457 image) give the same
  result for every test at every level. Minutes are for both machines running at
  once:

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
