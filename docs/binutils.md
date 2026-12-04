# binutils and native objects

- BFD bug, patched by `patches/binutils/pdp11-local-relocs.patch`:
  `pdp11_aout_swap_reloc_in` (`bfd/pdp11.c`) took the index of a local
  relocation from its symbol bits, which are 0, so local relocations against
  text, data, and bss became `*ABS*`.
  - Effect without the patch: `objdump -r` shows `*ABS*`. `objcopy` writes them
    back as `abs` and exits 0. Round-tripping patch level 457 `libc.a` and `crt0.o`
    changes relocations in 89 of 347 objects, and hello linked from the result
    fails.
  - Effect with the patch: 0 of 373 patch level 500 objects (347 at patch level
    457) have changed relocations, and hello linked from the round-tripped
    objects runs as 0410 and 0411 (patch level 457).
  - `ld` output for hello and `as` output for a test file are byte-identical
    with and without the patch.
- Other `objcopy` differences on native objects, not patched:
  - Filename symbols (type 037) and register symbols (type 024) are written as
    absolute (type 01). 109 filename symbols in `libc.a` are affected.
- BFD dropped the relocation words of an object file whose relocations are all
  zero and set `a_flag` to 1. Native `ld` rejects such a file with "No
  relocation bits". `patches/binutils/pdp11-object-relocs.patch` writes
  them for every object file. Executables are unchanged.
- `pdp11-aout-ranlib` on `libc.a`: same 713 index entries and member order.
  19 bytes differ: 17 in the `__.SYMDEF` member header (offsets 28-51), one in a
  member offset in the index (offset 5779), and the index padding (offset 12026).
- GNU `ld` rescans an archive until nothing more is pulled, where the native `ld`
  makes one pass, so `index_libc` in `stages/toolchain.sh` changes the
  `sysroot/cross` copy of `libc.a`:
  - Deletes `fakcu.o`, whose empty `_cleanup` a program could pull before the
    real one in `findfp.o`, giving two definitions.
  - Moves `acvt.o` and `ecvt.o` to just before `pfcom.o`. Both refer to `fltused`,
    which `pfcom.o` defines along with `__pfcom`. From after `fpfcom.o`, the other
    `__pfcom`, they let a program with `printf` and `ecvt` pull both.
  - Every libc symbol, alone and with `_printf`, `_sprintf`, `_fprintf`, `_scanf`,
    `_atof`, or `fltused`, then links with `crt0.o`, except `_monitor` and
    `_monstartup`, whose objects both define `mcount` and `moncontrol`. `printf`
    alone pulls `fpfcom.o`, and with `fltused` or `ecvt`, `pfcom.o`.
- BFD reads the native `crt0.o`, `libc.a` members, and archive index without
  errors.
- libgcc's `__main` needs `atexit`, which the native libc lacks. `test/main_stub.c`
  supplies an empty `__main`.
- `fsck -p` cannot check `/usr` without a scratch file. `scripts/guest.py` runs
  `fsck -p -t /tmp/fsck.scr`.
