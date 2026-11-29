# kilo

The `kilo` editor, github.com/antirez/kilo.

- Stage `kilo` builds the `kilo` editor at commit `323d93b` with
  `ports/kilo/kilo.patch`. Stage `kilo_test` runs `test/harness/kilotest.py`, which
  creates and reopens a file through telnet at each level, and as 0410. Passes on
  `pdp1183` and `pdp1153`. The patch waits 500 ms for the byte after `ESC` with
  `select`, because `read` ignores `VTIME`, and at 100 ms a loaded 11/83 splits arrow
  keys. It also enters raw mode before asking the
  terminal for its size. `ws_col` is 0 unless set with `stty`, and the reply must not
  wait for a newline.
- `kilo` at `-Os`, patched: text 19588 bytes, data 2626, bss 188.
