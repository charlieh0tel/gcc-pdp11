# oksh

`oksh`, github.com/ibara/oksh.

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
