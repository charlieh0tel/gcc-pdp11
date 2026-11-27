# dash

`dash` 0.5.13.5.

- `dash.patch`: removes `ulimit`, `~user`, mail checks, and fractions in `times`.
  `-DNO_PRINTF_BUILTIN` drops the `printf` builtin.
- `dash.h`: included before each source file. Shell arithmetic is `long`, not 64
  bits.
- Stage `dash`: `-Os -mcsv`, linked with overlays by `pdp11-2bsd-ovld` as 0431: base
  text 47744 bytes, window 15680 (`expand.o` and `parser.o`), a second overlay of 5840
  (`jobs.o`), data 10806, bss 198. Signal names come from the native header, through
  a host tool.
- Stage `dash_test`: `dash_test.sh` and `test/harness/dashtest.py` (`jobs`, `fg`,
  control-Z, `bg`, `kill %1`) on `PDP11_HOST`.
- Stage `dash_smoosh`: the smoosh shell tests on SIMH, each under `timeout.c`. 144 of
  186 pass; the failures are listed in `PLAN.md`.
