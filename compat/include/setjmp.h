/* See lib/setjmp.c for the layout, and for why native longjmp cannot be used. */
#ifndef _COMPAT_SETJMP_H_
#define _COMPAT_SETJMP_H_

typedef int jmp_buf[10];
typedef jmp_buf sigjmp_buf;

int setjmp(jmp_buf);
[[noreturn]] void longjmp(jmp_buf, int);

/* These save and restore the signal mask always. */
#define _setjmp setjmp
#define _longjmp longjmp
#define sigsetjmp(env, save_mask) setjmp(env)
#define siglongjmp longjmp

#endif
