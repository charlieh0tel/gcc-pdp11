#ifndef _COMPAT_SYS_SELECT_H_
#define _COMPAT_SYS_SELECT_H_

#include <strings.h>

#define select __native_select
#define pselect __native_pselect
#include_next <sys/select.h>
#undef select
#undef pselect

struct timeval;

int select(int, fd_set *, fd_set *, fd_set *, struct timeval *);

#endif
