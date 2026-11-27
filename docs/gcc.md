# GCC 16.2.0

## Bugs, fixed

In `patches/gcc/`, applied by stage `gcc`. All files are in `gcc/config/pdp11/`.
libgcc must be rebuilt after a compiler change. `make all-target-libgcc` does not
rebuild it on its own. Stage `gcc` builds from scratch.

- `patches/gcc/01-pdp11-mulhisi3.patch`: the input was tied to the low half of the
  32-bit pair, such as `r3`, but `mul` was emitted on the even register, such as
  `r2`, so the multiplicand was whatever `r2` held. `long` multiply gave wrong
  results at all four levels.
- `patches/gcc/02-pdp11-multiword-compare.patch`: `cmp hi; bne L; cmp lo; L: blt`
  applied a signed branch to the low-word comparison. 8 of 14 comparisons in a
  directed test were wrong at `-O1`, and libgcc's `___udivmodsi4` gave wrong
  `long` divide and modulo results, such as `70000000/1000` = 127. `cmpdi` had
  the same bug, and its length estimate was also too short.
- `patches/gcc/03-pdp11-ac0-default.patch`: GCC returned floating-point values
  through a hidden pointer by default, and native code returns them in `fr0`.
  `-mac0` is now the default, and `-mno-ac0` still overrides it.
- `patches/gcc/04-pdp11-load-base-register.patch`: a multiword load could overwrite
  its own address register, as in `mov (r0),r0` then `mov 02(r0),r1`, at `-O0` and
  `-O1`. The word that overwrites the address register is now loaded last.
- `patches/gcc/05-pdp11-right-shift.patch`: right shifts were expressed as `ashift`
  with a negative count, which is undefined in RTL, so optimizers removed valid
  code, as in `20120615-1`. A variable logical right shift by 0 lost bit 0. Byte
  logical shifts went left, and byte arithmetic shifts zero-extended. Right shifts
  now use `ashiftrt` and `lshiftrt`.
- `patches/gcc/06-single-bit-test-word-order.patch`, in `gcc/expr.cc`: a single bit
  test of a multiword value used a bit number that ignored word order, so
  `!(x & 2)` on a `long` tested bit 17.
- `patches/gcc/07-pdp11-rotate.patch`: rotates used `ashc` with a positive count on
  an odd register, which is a left shift, not a rotate. All rotates now go right.
- `patches/gcc/08-multiword-bit-field-order.patch`, in `gcc/expmed.cc`: run-time
  access to bit-fields wider than a word used a word order that disagreed with
  static initializers. Store and extract agreed with each other, so round trips
  passed. A whole 32-bit or 64-bit value at a byte boundary, such as a packed
  `long`, keeps ordinary value layout.
- `patches/gcc/09-pdp11-bswapsi.patch`: `bswapsi2` had its `mov` operands reversed,
  so it wrote to its source and returned whatever the destination held.
- `patches/gcc/10-pdp11-multiword-compare-autoinc.patch`: `cbranch` and `cmpsi`
  accepted a multiword auto-increment operand that later failed its constraints,
  an internal compiler error in `pr126405`. Such an operand would also be unsafe,
  because a multiword compare can stop after one word.
- `patches/gcc/11-pdp11-return-address.patch`: `__builtin_return_address(0)` read
  `2(sp)` in a function with no frame pointer. It now reads just below the
  arguments.
- `patches/gcc/12-pdp11-libgcc-bit-operations.patch`: libgcc lacked `__ffshi2`,
  `__clzhi2`, `__ctzhi2`, `__clrsbhi2`, `__popcounthi2`, and `__parityhi2`, which GCC
  calls for 16-bit `int`.
- `patches/gcc/13-pdp11-round-float-in-register.patch`: a conversion from `double`
  to `float` between registers emitted nothing, so `(float)d` and a returned `float`
  kept double precision and compared unequal to the same value in memory. It now
  goes through the stack with `stcdf` and `ldcfd`.
- `patches/gcc/14-pdp11-fltused.patch`: native `cc` emits `.globl fltused` in a file
  that uses floating point, which pulls `fltpr.o` from libc. GCC did not, so `%f`,
  `%e`, and `%g` printed `?`. A file with a floating point operand in a function now
  emits it. A program using floating point with `-nostdlib` must define `fltused`.
  Text of a program printing doubles: GCC 4124 bytes, native 4126. Programs with no
  floating point are unchanged.
- `patches/gcc/15-pdp11-float-evaluation-method.patch`: `FLT_EVAL_METHOD` is now 1,
  as the unit stays in double mode. Float expressions evaluate in double, and only
  assignments, casts, and returns round. In a test file, this is 130 bytes of text
  against 148 with rounding after each operation. `920710-1` now fails: it needs
  `16777217L` to be rounded to `float` in a comparison, which this method does not do.
- `patches/gcc/16-pdp11-float-registers-call-used.patch`: all floating point
  registers are now call used. Native code saves none, and native libc and libm
  overwrite `fr1` and up (`modf`, `atof`, `ldiv`, `sin`, `exp`). A value held in
  `fr4` across such a call was lost at `-O2` and `-Os`. Test: `test_float_across_call`
  in `test/math/`.
- `patches/gcc/17-pdp11-outer-return-address.patch`: `__builtin_return_address` with
  a count above 0 returns 0. It used to follow the frame pointer chain, which is
  right only for a caller that saves no registers other than `r5`. Code without the
  builtin is unchanged at every level (`test/abi`, `test/math`, `test/compat`).
- `patches/gcc/18-pdp11-csv.patch`: new option `-mcsv`, for overlay programs.
  Functions start with `jsr r5,csv` and end with `jmp cret`, the native frame:
  `r5` points at the saved `r5`, with the overlay number, `r4`, `r3`, and `r2` below
  it, then the locals. `r5` is always the frame pointer. Without `-mcsv`, the
  assembly of `test/abi` and `test/math` at four levels and of
  `gcc.c-torture/execute` at `-O1`, `-O2`, and `-Os` (4414 files) is byte-identical.
  Text of the `dash` objects at `-Os`: 51568 bytes with `-mcsv`, 51770 without.
- `patches/gcc/19-pdp11-di-memory-operands.patch`: a `long long` add or subtract of two
  memory operands into a register was an internal error at `-O1` and `-Os` with a
  frame pointer ("unable to find a register to spill"). The result takes `r0` to `r3`,
  `r5` is the frame pointer, and the two operands' base registers leave none. Before
  register allocation, two memory operands are now allowed only when the result is
  the first. Test: `ll_expression` in `test/math/`. Of 1697 files in
  `gcc.c-torture/execute`, `test/abi`, and `test/math`, the assembly of 3 to 5
  changes at `-O1`, `-O2`, and `-Os`. On SIMH, every torture test gives the same
  result as before at all four levels and at `-Os -mcsv`. libgcc code is unchanged.

## Open items

- A bit-field of exactly 32 or 64 bits at a byte boundary: a static initializer
  writes it low bits first, and run-time access uses value layout, so they
  disagree. Round trips work. This predates the patches. Not patched.
- Struct return differs from native and is not patched. Native returns a pointer
  to a static struct in `r0`. GCC passes a hidden pointer as the first argument.
  `-fpcc-struct-return` generates the same code. Do not return structs by value
  between GCC and native code. Struct arguments are compatible.
