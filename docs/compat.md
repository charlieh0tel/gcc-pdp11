# Compat headers and library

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
- `bsearch` is built with `-mcsv` (`COMPAT_CSV_MEMBERS` in `stages/compat.sh`): it returns to
  its caller after calling a function pointer, so in an overlay program it must restore
  the caller's overlay.
- Floating point output: a program referencing `fltused` pulls `fltfmt.o`. Others
  pull `nofltfmt.o`, which prints `?`, as native does. `COMPAT_MEMBERS` in `stages/compat.sh`
  sets the required archive order. `vfmt.c` must not use floating point.
- Text of a program calling `printf` once: 4776 bytes, against 3086 with native
  `printf`. `vfmt.o` and `vfprintf.o` are 2596 bytes of that. Native `doprnt.o`,
  `strout.o`, and `printf.o` are 994. `vfmt.c` divides by bytes so that it does not
  link libgcc 32-bit division.
- Stage `compat_test`: `test/compat/compat_test.c` at `-O0`, `-O1`, `-O2`, and `-Os`, as
  0410 and 0411, on `PDP11_HOST`. Passes on `pdp1183` and `pdp1153`.
