# GCC torture tests

- `gcc.c-torture/execute` runs through DejaGnu, using board
  `test/dejagnu/pdp11-2bsd.exp`. Both stages use `build/gcc/gcc/xgcc` and share
  `build/gcc/gcc/testsuite`, so run one at a time in a build directory.
- Stage `torture`: `PDP11_PASSWORD=... ./build.sh torture`, on `PDP11_HOST`.
  `test/harness/testserver.py` holds one FTP and one telnet session open, and tests run
  under `/bin/sh`. Results: `build/torture-<level>.sum` and `.log`.
- Stage `torture_simh`: `./build.sh torture_simh`, with `test/harness/simhserver.py` and
  `test/harness/simh-scratch.ini`, on a scratch copy of the patch level 500 RA92 image
  in `build/torture-simh`. Programs link against the patch level 500 libc. Programs
  reach the guest on a second disk; `test.ini` disables Ethernet. Results: `build/torture-simh-<level>.sum` and `.log`.
- `PDP11_TORTURE_TESTS` selects tests, such as `execute.exp=20000*`.
  `PDP11_TORTURE_LEVEL` sets the level, with `O1` as the default.
- Status 998 means the program ran past 600 seconds and was stopped. Status 999
  means it could not be transferred or started.
- Results on SIMH, patch level 500 image and libc, all 19 patches. Of 1692 test
  files, 115 to 117 report unsupported:

| Level | Ran and passed | Failed at run time | Failed to compile | Internal errors | `.sum` pass/fail/unresolved |
|-------|----------------|--------------------|-------------------|-----------------|-----------------------------|
| `-O0` | 1545           | 9                  | 22                | 0               | 3099/31/22                  |
| `-O1` | 1547           | 6                  | 22                | 0               | 3100/28/22                  |
| `-O2` | 1548           | 6                  | 22                | 0               | 3102/28/22                  |
| `-Os` | 1549           | 6                  | 22                | 0               | 3104/28/22                  |

- With patch level 457 and the first 16 patches, `pdp1183`, `pdp1153`, and SIMH gave
  the same result for every test at every level, taking 78 to 89 minutes per level
  with both machines running at once. There, the 9 `printf` tests below also failed
  at run time, and `930513-1`, `991112-1`, and `pr78622` failed to compile.

- SIMH takes 9 minutes per level.
- `PDP11_TORTURE_CSV=1` compiles the tests with `-mcsv`. On SIMH with all 18
  patches and patch level 457, `-O0`, `-O1`, `-O2`, and `-Os` give the same result for
  every test as without it. With all 19 and patch level 500, `-Os` does.
- `PDP11_TORTURE_COMPAT=1` uses the headers and library from stage `compat`. Results
  on SIMH with all 17 patches:

| Level | Ran and passed | Failed at run time | Failed to compile | Internal errors | `.sum` pass/fail/unresolved |
|-------|----------------|--------------------|-------------------|-----------------|-----------------------------|
| `-O0` | 1558           | 10                 | 13                | 0               | 3126/23/13                  |
| `-O1` | 1560           | 7                  | 13                | 0               | 3127/20/13                  |
| `-O2` | 1561           | 7                  | 13                | 0               | 3129/20/13                  |
| `-Os` | 1562           | 7                  | 13                | 0               | 3131/20/13                  |

- With all 19 patches, patch level 500, and `-Os`: 1559 pass, 10 fail at run time,
  13 fail to compile, 0 internal errors, `.sum` 3128/23/13. The extra run failures,
  `fprintf-2`, `printf-2`, and `user-printf`, call `tmpnam`, which makes names in
  `/var/tmp`, and the image has no `/var/tmp`. With it made, they pass.
- Failures with compat at patch level 457 are all target limits:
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
- Patch level 457 `printf` returns 0, which fails `fprintf-1`, `fprintf-chk-1`,
  `printf-1`, `printf-chk-1`, `vfprintf-1`, `vfprintf-chk-1`, `vprintf-1`,
  `vprintf-chk-1`, and `pr79327`. Patch level 500 `printf` returns the count.
- Failures at run time, all levels:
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
  - Native headers: `pr41463`, `pr58831`, `stkalign`, `strcmp-1`, `strlen-1`,
    `strncmp-1`, `pr117432`.
  - Missing library function: `pr44683` (`copysign`).
- `-msoft-float` makes `cc1` recurse until it crashes. Not supported here.
- `tcsh` 6.00.00 on these machines closes a session after about 300 commands,
  which is why tests run under `/bin/sh`. Which resource it exhausts is not
  established.
