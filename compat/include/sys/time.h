#ifndef _COMPAT_SYS_TIME_H_
#define _COMPAT_SYS_TIME_H_

#include <sys/types.h>

/* Native first: it defines struct timespec, which <time.h> uses. */
#include_next <sys/time.h>
#include <time.h>

int adjtime(const struct timeval *, struct timeval *);
int getitimer(int, struct itimerval *);
int gettimeofday(struct timeval *, struct timezone *);
int setitimer(int, const struct itimerval *, struct itimerval *);
int settimeofday(const struct timeval *, const struct timezone *);
int utimes(const char *, const struct timeval[2]);

#endif
