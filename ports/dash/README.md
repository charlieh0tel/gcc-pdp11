# dash

`dash`, gondor.apana.org.au/~herbert/dash.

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
- `dash` generates its signal names with a tool run on the host. It must read native
  signal numbers: Linux `SIGUSR1` is 10, which is `SIGBUS` here.
