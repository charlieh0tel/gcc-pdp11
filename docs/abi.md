# ABI test

Sources: `test/abi/` and `test/math/`. Each ABI file is built by both compilers,
giving four pairings of `abi_main.c` and `abi_lib.c`. Native objects come from
`cc -O -c` on `pdp1183`, patch level 457, and link against the patch level 500
libc. GCC uses `-std=gnu89` at `-O0`, `-O1`, `-O2`, and `-Os`. `test/math/` is GCC
only.

Results with all 16 GCC patches, as 0410 and 0411. `pdp1183` and `pdp1153` give the
same result, each with native objects it compiled.

| Binary                              | Result                                 |
|-------------------------------------|----------------------------------------|
| Native, native (native `ld`)        | Pass                                   |
| Native, native (GNU `ld`)           | Pass                                   |
| GCC, GCC at all four levels         | Pass                                   |
| GCC main, native library            | Struct return tests fail, others pass  |
| Native main, GCC library            | Bus error at struct return, after the struct argument tests pass |
| `math` at all four levels           | Pass                                   |

apout is not a valid reference for these tests. It fails `lmod`, `uldiv`, and
`dregs-value` on native code that passes on the 11/83, and `atof` aborts the host
process.

Stages `abi_hardware` and `abi_guest` exit nonzero because of struct return,
listed under open items below.
