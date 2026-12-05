# Overlays

2.11BSD overlay programs (a.out 0431) have a base and up to 15 overlays of text,
each overlay mapped in turn into one window. Data, bss, and the stack still share
one 64K space.

- Layout: the base and the window each start on an 8K boundary, so the base rounded
  up to 8K plus the largest overlay rounded up to 8K must be at most 64K.
- Size limit: the kernel's `MAXMEM` (`sys/h/param.h`, `(300*16)` clicks; boot message
  `user mem = 307200`) caps text, all overlays, data, bss, and stack together at about
  300K, or `exec` fails with `ENOMEM`. Tested on `pdp1183`: 291328 bytes of text with
  390 of data runs; 267264 of text with 40390 of data does not. `bash` 5.3 with
  `--enable-minimal-config` links (12 overlays) but needs about 366K, so it is not built.
- Runtime, from native libc `csv.o`: the native `ld` puts a stub in the base for
  each global function of an overlay (`mov $function+4,r1; jsr r5,ovhndlrN`, 8 bytes).
  `ovhndlrN` maps overlay N with `emt 0` if needed and builds the `csv` frame,
  saving the caller's `__ovno`, then enters 4 bytes into the function. `cret`
  maps the caller's overlay again if its return address is above `_etext`.
- So every GCC function in an overlay program is compiled with `-mcsv`, including
  base functions, which may be called from one overlay and call another. Library
  members that never call a function pointer (libgcc, native libc, most of compat)
  need not be.
- A stdio callback, in the `_fops` of a `FILE` the program builds, must be in the
  base. Compat stdio members are built without `-mcsv`, so after a callback in an
  overlay, `fprintf` and the like return to their caller with the callback's overlay
  still mapped. Native libc has no `funopen`.
- A function pointer must hold the stub, not the function's address in its overlay,
  which is valid only while that overlay is mapped. GNU `as` relocates a function
  address taken in the function's own object, global or static, against the text
  segment, so the native `ld` gives the overlay address. `ovld.py` relocates each
  such address in a movable object against the function's symbol instead, so it gets
  the stub, and makes a static function so used global as `NAME.ovld.oN`. Native
  `cc` keeps the limit for static functions, signal handlers included.
- `scripts/ovld.py` links an overlay program. Stage `compat` writes the driver
  `tools/bin/pdp11-2bsd-ovld`, which takes a `pdp11-2bsd-cc` link command, so it can
  be a Makefile's `CCLD`. It links once with GNU `ld` to learn which library members
  the program needs. `crt0.o` and the members of the system archives (compat, native
  libc, libgcc: the driver names their directories with `--system-library`) go in the
  base. The objects and the members of the program's own archives are split into the
  base and overlays, and everything is linked as plain objects with the native `ld`
  under apout. Automatic layout: the smallest window that works; as many small objects
  as fit go in the base, and the rest are packed largest first. `--overlay FILE,FILE`
  and `--base FILE` choose by hand (a member is `ARCHIVE(MEMBER)`), and `--verbose`
  prints the layout. An object file is the smallest unit.
- The native `ld` puts an 8 byte stub in the base for each global function in an
  overlay. `ovld.py` makes local each global function of a movable object that no
  linked file refers to by name and whose address the object does not take, so it
  gets no stub. GNU `as` resolves calls within one object without the symbol, so this
  is safe. For `bash`, 265 of 1015 global functions need no stub.
- Native `ld`: patch level 500 `/bin/ld`, SHA-256
  `b2eacbd81563fd63034f3e42a509e602bd8cf64f53c7e083a340d6e787d5196f`, unpacked by
  stage `sysroot` into `sysroot/bin`. Under apout it needs `getdtablesize` to fit
  in 16 bits, so `ovld.py` lowers the open file limit to 64. Archives are avoided:
  native `ar` and `ld` do not read GNU `ar` long names, and plain objects give the
  native `ld` the same members GNU `ld` chose.
- `ovld.py` fails if GNU `ld` dies (collect2 reports `terminated with signal`), since
  its map may then list only some members.
- apout is patched (`patches/apout/max-args.patch`) to take up to 1024 arguments, for
  native `ld` commands that name hundreds of objects. Unpatched, it keeps 200 and writes
  past its table.
- Stage `overlay_test` builds `test/overlay` with `overlay_a.c` and `overlay_b.c` in
  their own overlays, and checks a `longjmp` into the other overlay, `bsearch`
  calling into the other overlay, and calls through pointers to overlay functions,
  including a static function and one whose address is taken in its own file, called
  from the other overlay.
  Passes under apout and on `pdp1183` and `pdp1153`. With the compat `setjmp` and
  `bsearch` from before overlay support, it hangs under apout.
