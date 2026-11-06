#ifndef _COMPAT_SETJMP_H_
#define _COMPAT_SETJMP_H_

typedef int jmp_buf[10];

int setjmp(jmp_buf);
[[noreturn]] void longjmp(jmp_buf, int);

#endif
