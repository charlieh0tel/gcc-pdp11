#ifndef _COMPAT_SYS_SELECT_H_
#define _COMPAT_SYS_SELECT_H_

#include <strings.h>

#define select __native_select
#define pselect __native_pselect
#include_next <sys/select.h>
#undef select
#undef pselect

struct timeval;
struct timespec;

/* Native <sys/types.h> includes this file before <signal.h> defines sigset_t,
   so the mask has the native sigset_t type, unsigned long. */
int pselect(int, fd_set *, fd_set *, fd_set *, const struct timespec *,
            const unsigned long *);
int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);

#endif
