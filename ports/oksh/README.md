# oksh

`oksh` 7.9, github.com/ibara/oksh release tarball.

- `oksh.patch`: variable attributes go up to bit 24, so they are `long`. `LINE` is
  512, not 4096. `ulimit` has the six limits 2.11BSD has. A login shell cannot
  `suspend`. The default `PATH` is fixed, with no `confstr`. vi editing is left out.
  The Makefile links with `CCLD`.
- `pconfig.h`: replaces the one `configure --no-thanks` writes, since `configure`
  cannot run its test program.
- Stage `oksh`: `-Os -mcsv -DSMALL`, emacs editing only, linked with overlays by
  `pdp11-2bsd-ovld` as 0431: base text 48256 bytes, 8 overlays, window 16320, data
  18696, bss 2576, 187672 in all. Shell arithmetic is 64 bits.
- Stage `oksh_test`: `oksh_test.sh` and `test/harness/okshtest.py` (emacs editing,
  history, `jobs`, `fg`, control-Z, `bg`, `kill %1`) on `PDP11_HOST`.
