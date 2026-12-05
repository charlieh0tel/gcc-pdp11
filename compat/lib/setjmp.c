/* Native longjmp restores r2, r3, and r4 by walking the r5 chain through frames
   made by csv. GCC frames have another layout, and code without a frame pointer
   uses r5 for anything, so it restores garbage or faults. These restore the
   registers as they were at setjmp, which works whatever frames lie between.

   jmp_buf, in words:
     0 sp at entry, pointing at the return address
     1 r5
     2 r2
     3 r3
     4 r4
     5 return address, as later calls overwrite the stack slot
     6, 7 signal mask
     8 overlay number, __ovno from the native csv.o
     9 nonzero if words 6 and 7 hold a saved signal mask

   setjmp saves the mask; __sigsetjmp saves it if its second argument is nonzero,
   and longjmp restores it only if saved.

   sigprocmask with how 3, SIG_SETMASK, and a null set only reads the mask. Native
   code preserves r2, r3, r4, and r5. Unlike native longjmp, this does not restore
   the signal stack flags.

   longjmp maps the overlay that called setjmp, with emt 0 as the native cret
   does. Overlay 0 means the base, which is always mapped. */

__asm__(
    ".text\n"
    ".even\n"
    ".globl _setjmp\n"
    "_setjmp:\n"
    "  mov $1, r1\n"
    "  br 3f\n"
    ".globl ___sigsetjmp\n"
    "___sigsetjmp:\n"
    "  mov 4(sp), r1\n"
    "3:\n"
    "  mov 2(sp), r0\n"
    "  mov sp, (r0)\n"
    "  mov r5, 2(r0)\n"
    "  mov r2, 4(r0)\n"
    "  mov r3, 6(r0)\n"
    "  mov r4, 010(r0)\n"
    "  mov (sp), 012(r0)\n"
    "  mov __ovno, 020(r0)\n"
    "  mov r1, 022(r0)\n"
    "  beq 4f\n"
    "  add $014, r0\n"
    "  mov r0, -(sp)\n"
    "  clr -(sp)\n"
    "  mov $3, -(sp)\n"
    "  jsr pc, _sigprocmask\n"
    "  add $6, sp\n"
    "4:\n"
    "  clr r0\n"
    "  rts pc\n"
    ".globl _longjmp\n"
    "_longjmp:\n"
    "  mov 2(sp), r2\n"
    "  mov 4(sp), r3\n"
    "  tst 022(r2)\n"
    "  beq 5f\n"
    "  mov r2, r0\n"
    "  add $014, r0\n"
    "  clr -(sp)\n"
    "  mov r0, -(sp)\n"
    "  mov $3, -(sp)\n"
    "  jsr pc, _sigprocmask\n"
    "  add $6, sp\n"
    "5:\n"
    "  mov r3, r0\n"
    "  bne 1f\n"
    "  inc r0\n"
    "1:\n"
    "  mov r0, r4\n"
    "  mov 020(r2), r0\n"
    "  beq 2f\n"
    "  cmp r0, __ovno\n"
    "  beq 2f\n"
    "  emt 0\n"
    "  mov r0, __ovno\n"
    "2:\n"
    "  mov r4, r0\n"
    "  mov (r2), sp\n"
    "  mov 2(r2), r5\n"
    "  mov 012(r2), (sp)\n"
    "  mov 010(r2), r4\n"
    "  mov 6(r2), r3\n"
    "  mov 4(r2), r2\n"
    "  rts pc\n");
