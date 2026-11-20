/* Native <signal.h> declares handlers as int (*)(), which C23 reads as taking no
   arguments, so its declarations of them move aside. */
#ifndef _COMPAT_SIGNAL_H_
#define _COMPAT_SIGNAL_H_

#include <sys/types.h>

#define signal __native_signal
#define sigaction __native_sigaction
#define sigvec __native_sigvec
#define sig_t __native_sig_t
#define sigblock __native_sigblock
#define sigsetmask __native_sigsetmask
#define sigpause __native_sigpause
#include_next <signal.h>
#undef sigblock
#undef sigsetmask
#undef sigpause
#undef signal
#undef sigaction
#undef sigvec
#undef sig_t

#undef SIG_DFL
#undef SIG_IGN
#undef SIG_ERR

typedef int sig_atomic_t;
typedef void (*sighandler_t)(int);
typedef sighandler_t sig_t;

#define SIG_DFL ((sighandler_t)0)
#define SIG_IGN ((sighandler_t)1)
#define SIG_ERR ((sighandler_t)-1)

/* Layout of native struct sigaction. */
struct sigaction {
  sighandler_t sa_handler;
  sigset_t sa_mask;
  int sa_flags;
};

/* Layout of native struct sigvec. */
struct sigvec {
  sighandler_t sv_handler;
  long sv_mask;
  int sv_flags;
};

int kill(pid_t, int);
int killpg(int, int);
int raise(int);
int sigaction(int, const struct sigaction *, struct sigaction *);
sighandler_t signal(int, sighandler_t);
long sigblock(long);
long sigsetmask(long);
int sigpause(long);
int sigpending(sigset_t *);
int sigprocmask(int, const sigset_t *, sigset_t *);
int siginterrupt(int, int);
int sigsuspend(const sigset_t *);
int sigvec(int, struct sigvec *, struct sigvec *);

#endif
