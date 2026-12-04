/* ISO additions over the native <signal.h>. */
#ifndef _COMPAT_SIGNAL_H_
#define _COMPAT_SIGNAL_H_

#include <sys/types.h>
#include_next <signal.h>

/* Native SIG_DFL, SIG_IGN, and SIG_ERR have type void (*)(), which C23 reads as
   taking no arguments. */
#undef SIG_DFL
#undef SIG_IGN
#undef SIG_ERR

typedef int sig_atomic_t;
typedef sig_t sighandler_t;

#define SIG_DFL ((sig_t)0)
#define SIG_IGN ((sig_t)1)
#define SIG_ERR ((sig_t)-1)

int raise(int);

#endif
