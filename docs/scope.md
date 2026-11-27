# Scope

- Goal: port modern C programs to 2.11BSD. `int` stays 16 bits.
- No IEEE floating point. Programs use the native F and D formats.
- No soft float and no 11/23: 2.11BSD needs split I and D, and `/README` does not
  expect that to change.
- GCC programs link native system archives. Programs mixing native and GCC user
  objects are not supported. Struct-returning native functions (`inet_makeaddr`,
  `dbm_fetch`, `dbm_firstkey`, `dbm_nextkey`) get wrappers.
- User space is not rebuilt with GCC.
- Native libc is not rebuilt with GCC. Text of the 153 C members that compile
  unchanged: native 38726 bytes, GCC `-Os` 40338 (+4.2%), `-O1` 44118 (+13.9%), `-O2`
  47106 (+21.6%). Assembly members and `ns/` are not counted. 15 more members do not
  compile: at least `gen/qsort.c` declares a function `static` after an implicit use.
  Source: `/usr/src/lib/libc` on `pdp1183`.
