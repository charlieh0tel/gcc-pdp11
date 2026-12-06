# Compat headers and library

`compat/include` has ISO and POSIX headers, and `compat/lib` has the add-on library
`libcompat.a`. Stage `compat` builds them after `sysroot`, and writes the driver
`tools/bin/pdp11-2bsd-cc`. C23 is the default, and all headers are prototyped. The
driver links 0411, or 0410 with `-Wl,-n`, in the order
`crt0.o objects -lcompat -lc -lgcc -lc -lcompat`. Not picolibc.

- Stage `compat` also writes `tools/lib/gcc/pdp11-aout/16.2.0/specs`, which gives a
  plain `pdp11-aout-gcc` the same headers, startup file, and libraries, so no program
  gets native `setjmp` and `longjmp` by accident. With `-nostdinc`, the command line
  sets all of these, as stages `hello`, `abi`, and `torture` without
  `PDP11_TORTURE_COMPAT` do. `xgcc` in the build tree reads the same file.
- Search order: `compat/include`, GCC's headers, then the patch level 500 headers.
  GCC's `stddef.h`, `stdarg.h`, `stdbool.h`, and `float.h` are used as they are.
- Native header problems the shims handle:
  - `sys/types.h`: `size_t` is `unsigned int`, and GCC's is `short unsigned int`. It
    includes `sys/select.h`, which includes `strings.h`, so the compat `sys/types.h`
    includes `strings.h` before it renames `size_t`.
  - `netdb.h`, `pwd.h`, `ndbm.h`, and `sys/dir.h` declare functions without
    parameters, which C23 reads as taking none. The compat headers declare them
    again, except `gethostent`, which libc lacks. Native `closedir` returns
    nothing.
  - `machine/limits.h`, from `limits.h` and `sys/param.h`: `USHRT_MAX` and
    `SHRT_MIN` are decimal, so they have type `long`. The compat `machine/limits.h`
    restores GCC's values after it.
  - `stdint.h`: `intmax_t` is 32-bit, and GCC's is `long long`. `compat/include`
    uses GCC's `stdint.h` in its place.
  - `signal.h`, `sys/ioctl.h`, and others use `restrict`, a keyword only from C99.
    Before C99, the compat `sys/types.h` defines it as `__restrict`.
  - `signal.h`: `SIG_DFL`, `SIG_IGN`, and `SIG_ERR` have type `void (*)()`, which C23
    reads as taking no arguments. No `sig_atomic_t` or `raise`.
  - `fcntl.h`: `open` takes a `char *` path.
  - `sys/wait.h`: status macros take a `union wait`.
  - `sys/stddef.h`: defines the guard of GCC's `stddef.h`, so `size_t` went missing after
    `sys/param.h`.
  - `sys/stat.h`: no `S_ISLNK`, `S_ISFIFO`, or `S_ISSOCK`. `sys/resource.h`: no `rlim_t`.
    `sys/times.h`: does not include `time_t`. `sys/types.h`: no `useconds_t`. `errno.h`: no `EILSEQ` or `EOVERFLOW`, which map to `EINVAL` and `ERANGE`.
  - No prototypes: `wait3`, `getrlimit`, `times`, `htonl`, `htons`, `ntohl`, `ntohs`,
    `pselect`, `tzset`, `ioctl`. The `pselect` mask has the native `sigset_t` type,
    `unsigned long`, because native `sys/types.h` includes `sys/select.h` before
    `signal.h` defines `sigset_t`.
  - No `socklen_t` (now `int`, which the native socket calls take), no
    `WIFCONTINUED` (always 0: the kernel never reports a continued child), no
    `WCOREDUMP` (now bit `0200` of the status), and no
    `_POSIX_VERSION` (now `198808L` in `unistd.h`).
  - `sys/ioctl.h`: `ECHO`, `FLUSHO`, `NOFLSH`, `PENDIN`, and `TOSTOP` are `sgtty`
    flags with other values than in `termios.h`. `termios.h` keeps its values in
    either include order, and defines `LFLUSHO`, `LNOFLSH`, `LPENDIN`, and `LTOSTOP`,
    which native `sys/ioctl.h` derives from the `sgtty` flags, with their native
    values.
  - `sys/time.h`: defines `struct timespec`, so `time.h` includes it rather than
    defining it again, which C before C23 rejects.
  - `curses.h`: no prototypes, and `bool` and `reg` are macros. `echo()` and
    `noecho()` use `ECHO`, which after `termios.h` is the POSIX flag, `sgtty`
    `TANDEM`. The compat `curses.h` declares the `libcurses.a` and `libtermcap.a`
    functions, restores `bool` and `reg`, and uses the `sgtty` `ECHO` value. Its
    `printw` and `scanw` families are `static inline` over the compat `vsnprintf`
    and `vsscanf`, since native ones format through native `__svfprintf`; a
    library member would come after `-lcurses` on the link line. `delwin`,
    `idlok`, `mvcur`, `scroll`, and `touchwin` return no value and are declared
    `void`. Link with `-lcurses -ltermcap`.
- Added or replaced in `libcompat.a`:
  - Replaced: the `printf` family, which returns a count and handles `%lld`, `%zu`,
    `%td`, `%jd`, `%a`, `%ls`, and `%lc`. A wide character above 255 fails with
    `EILSEQ`. Floating point digits past a precision of 40 are zeros. The `scanf` family, because native `__svfscanf` stores `%hhd`
    as an `int` and `%lld` as a `long`, with `vsscanf`, which native libc lacks.
    `err`, `errx`, `warn`, `warnx`, and their `v` forms, in place of native `err.o`,
    which formats through native `__svfprintf`: no floating point and no `%lld`. The
    compat `err.h` declares the `v` forms with `va_list`, which the native one gives as
    `char *`, and adds format and `noreturn` attributes.
    `exit`, with `atexit`. `strcmp`, `strncmp`, `memcmp`, `memchr`, and
    `memccpy`, because native code compares signed bytes. GCC folds constant calls as
    unsigned. `memset` and `memcpy`, because native code stops at a count of 32768;
    they call native `bzero` and `bcopy`.
    `setjmp` and `longjmp`, because native `longjmp` restores `r2` to `r4` by walking `csv`
    frames, and GCC code faults or gets wrong values. `longjmp` also maps the overlay
    that called `setjmp`, from `__ovno` saved in word 8 of the `jmp_buf`. Word 9 is
    nonzero if `setjmp`, or `sigsetjmp` with a nonzero second argument, saved the
    signal mask, which `longjmp` then restores. `_setjmp` does not save it. `getpgrp`
    takes no argument. `setenv` and `unsetenv`, with `putenv`, which native libc
    lacks: `putenv` keeps the caller's string, and native `unsetenv` returns
    nothing. They fail with `EINVAL` for a bad name.
    `getgroups` returns the count for a size of 0. `usleep` takes a `useconds_t` and
    returns 0; native `usleep` takes a `long` and returns nothing.
    `malloc`, `realloc`, and `free`, in place of native `malloc.o`: native
    `free(NULL)` and `realloc(NULL, n)` corrupt its arena, `malloc(0)` returns null,
    sizes near 65535 wrap to small blocks, and `realloc` frees the block before it
    allocates. With all three in one member, a link gets either these or native
    `malloc.o`, and native libc members use the same allocator as the program.
    `calloc`, which checks the product.
    `setlocale`, for the C locale only, because native `setlocale` rejects `"POSIX"`.
    `closedir`, which returns 0.
  - Added: `asprintf`, `vasprintf`, `getline`, `getdelim`,
    `strtod`, `strtoll`, `strtoull`, `atoll`, `div`, `ldiv`, `lldiv`, `labs`, `llabs`,
    `bsearch`, `reallocarray`, `fgetpos`, `fsetpos`, `remove`, `raise`,
    `getcwd`, `sysconf`, `basename`, `dirname`, `stpcpy`, `strlcpy`, `strlcat`, `strnlen`, `strndup`,
    `strtok_r`, `strcoll`, `strxfrm`, `fmod`, `trunc`, `round`, `copysign`, `clock`,
    `difftime`, `mktime`, `clock_gettime`, and `nanosleep`.
    Function forms of `feof`, `ferror`, and `fileno`. `stpncpy`, `strsignal`,
    `setpgid`, `tcgetpgrp`, `tcsetpgrp`, `sigsetjmp`, and `siglongjmp`. For the C locale,
    `mbrtowc`, `mbrlen`, `mbsinit`, `mbsrtowcs`, `wcrtomb`, `wcschr`, `wcslen`, `wcwidth`,
    `wctype`, `iswctype`, and the `isw` functions.
  - Wrappers for struct return: `dbm_fetch`, `dbm_firstkey`, `dbm_nextkey`,
    `inet_makeaddr`.
  - `termios.h` over the `sgtty` mode word, the local mode word, `tchars`, and
    `ltchars`, mapped as 4.4BSD `tty_compat.c` does; the comment in
    `compat/lib/termios.c` lists the mapping. `TCSADRAIN` waits for `TIOCOUTQ` to
    reach 0. Bad actions and speeds fail with `EINVAL`. No driver equivalent: `IXON`
    off, `ECHOK`, `ECHONL`, `IEXTEN` off, parity, character size, and stop bits.
- Limits: `VMIN` and `VTIME` are stored for each descriptor, and `read` ignores them. `copysign` sees no
  negative zero, which the format lacks. `CLOCK_MONOTONIC` reads the time of day, as
  the system has no monotonic clock. `mktime` gives a time in a gap the clock skips
  the offset before the gap, and a time that occurs twice the earlier instant; for a
  `tm_isdst` that differs from the offset in effect, it looks for the other offset a
  day, 91 days, and 183 days away. Not provided: other wide character
  functions, `getopt_long`, `realpath`, and `float` math such as `sqrtf`.
- `bsearch` is built with `-mcsv` (`COMPAT_CSV_MEMBERS` in `stages/compat.sh`): it returns to
  its caller after calling a function pointer, so in an overlay program it must restore
  the caller's overlay.
- Floating point output and input: a program referencing `fltused` pulls `fltfmt.o`.
  Others pull `nofltfmt.o`, which prints `?` and stores nothing for `%f` input.
  `COMPAT_MEMBERS` in `stages/compat.sh` sets the required archive order: each of
  `vfmt` and `vscan` after its callers and before `nofltfmt`. `vfmt.c` and `vscan.c`
  must not use floating point.
- Native `printf` returns a count and has `snprintf`, but no `long long` or C99
  length modifiers: `%lld` prints the wrong value.
- Text of a 0410 program with one `printf("%d\n", argc)`: 6230 bytes, against 3684
  with native `printf`. `vfmt.o` and `vfprintf.o` are 3030 bytes of that. Native
  `vfprintf.o`, `printf.o`, and `fpfcom.o` are 1248. `vfmt.c` divides by bytes so that
  it does not link libgcc 32-bit division.
- Stage `compat_test`: `test/compat/compat_test.c` and `compat_stdio_test.c` at `-O0`,
  `-O1`, `-O2`, and `-Os`, as 0410 and 0411, on `PDP11_HOST`. Two programs, so that
  each fits 64K at `-O0`. Also `compat_curses_test.c` at `-Os` as 0411, linked
  with `-lcurses -ltermcap`, with windows in memory and no terminal. All pass on
  SIMH at patch level 500. At patch level 457, the
  test, then one program with fewer checks, passed on `pdp1183` and `pdp1153`.
