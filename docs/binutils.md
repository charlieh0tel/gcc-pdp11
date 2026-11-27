# binutils and native objects

- BFD bug, patched by `patches/binutils/pdp11-local-relocs.patch`:
  `pdp11_aout_swap_reloc_in` (`bfd/pdp11.c`) took the index of a local
  relocation from its symbol bits, which are 0, so local relocations against
  text, data, and bss became `*ABS*`.
  - Effect without the patch: `objdump -r` shows `*ABS*`. `objcopy` writes them
    back as `abs` and exits 0. Round-tripping `libc.a` and `crt0.o` changes
    relocations in 89 of 347 objects, and hello linked from the result fails.
  - Effect with the patch: 0 of 347 objects have changed relocations, and hello
    linked from the round-tripped objects runs as 0410 and 0411.
  - `ld` output for hello and `as` output for a test file are byte-identical
    with and without the patch.
- Other `objcopy` differences on native objects, not patched:
  - Filename symbols (type 037) and register symbols (type 024) are written as
    absolute (type 01). 101 filename symbols in `libc.a` are affected.
- BFD dropped the relocation words of an object file whose relocations are all
  zero and set `a_flag` to 1. Native `ld` rejects such a file with "No
  relocation bits". `patches/binutils/pdp11-object-relocs.patch` writes
  them for every object file. Executables are unchanged.
- `pdp11-aout-ranlib` on `libc.a`: same 673 index entries and member order.
  19 bytes differ, all in the `__.SYMDEF` member header (offsets 25-51).
- GNU `ld` with the native `libc.a` order: a program with `sprintf` and `exit`
  pulled the empty `_cleanup` in `fakcu.o`, then the real one in `findiop.o`, because
  `doprnt.o` follows both. `index_libc` in `stages/toolchain.sh` moves every member after
  `fakcu.o` to just before `strout.o`. Every libc symbol, alone and with `_printf`,
  `_sprintf`, `_atof`, or `fltused`, then links with `crt0.o`, except `_monitor` and
  `_monstartup`, whose objects both define `mcount` and `moncontrol`.
- BFD reads the native `crt0.o`, `libc.a` members, and archive index without
  errors.
- libgcc's `__main` needs `atexit`, which the native libc lacks. `test/main_stub.c`
  supplies an empty `__main`.
- The native `stdio.h` does not declare `printf`, and native headers need
  `-std=gnu89` because they are not prototyped.
- Default `tar ch` of `usr/include` follows symlinks into the kernel tree, so
  `sysroot/usr/include` also holds kernel sources, and `usr/include/lonex` is a
  dangling symlink on the guest.
- `fsck -p` cannot check `/usr` without a scratch file. Use
  `fsck -t /tmp/fsck.scr /dev/rxp0e`.
