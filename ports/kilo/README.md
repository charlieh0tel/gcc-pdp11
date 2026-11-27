# kilo

The `kilo` editor, github.com/antirez/kilo commit `323d93b`.

- `kilo.patch`: waits 500 ms for the byte after `ESC` with `select`, because `read`
  ignores `VTIME`, and at 100 ms a loaded 11/83 splits arrow keys. Enters raw mode
  before asking the terminal for its size: `ws_col` is 0 unless set with `stty`, and
  the reply must not wait for a newline.
- Stage `kilo`: built at `-O0`, `-O1`, `-O2`, `-Os`, and as 0410.
- Stage `kilo_test`: `test/harness/kilotest.py` creates and reopens a file over
  telnet with each binary.
- Size at `-Os`: text 19588 bytes, data 2626, bss 188.
