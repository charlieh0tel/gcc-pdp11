/* See lib/setjmp.c for the layout, and for why native longjmp cannot be used. */
#ifndef _COMPAT_SETJMP_H_
#define _COMPAT_SETJMP_H_

typedef int jmp_buf[10];
typedef jmp_buf sigjmp_buf;

int setjmp(jmp_buf);
[[noreturn]] void longjmp(jmp_buf, int);

/* setjmp saves the signal mask, and _setjmp does not. longjmp restores it if
   saved. */
int __sigsetjmp(sigjmp_buf, int) __attribute__((returns_twice));
#define sigsetjmp(env, save_mask) __sigsetjmp(env, save_mask)
#define _setjmp(env) __sigsetjmp(env, 0)
#define _longjmp longjmp
#define siglongjmp longjmp

#endif
