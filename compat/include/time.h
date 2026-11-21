#ifndef _COMPAT_TIME_H_
#define _COMPAT_TIME_H_

#include <stddef.h>
#include <sys/types.h>

#define CLOCKS_PER_SEC 60L
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1

typedef long clock_t;
typedef int clockid_t;

/* Layout of native struct tm, filled by libc. */
struct tm {
  int tm_sec;
  int tm_min;
  int tm_hour;
  int tm_mday;
  int tm_mon;
  int tm_year;
  int tm_wday;
  int tm_yday;
  int tm_isdst;
  long tm_gmtoff;
  char *tm_zone;
};

/* struct timespec comes from native <sys/time.h>. */
#include <sys/time.h>

char *asctime(const struct tm *);
clock_t clock(void);
int clock_gettime(clockid_t, struct timespec *);
char *ctime(const time_t *);
double difftime(time_t, time_t);
struct tm *gmtime(const time_t *);
struct tm *localtime(const time_t *);
time_t mktime(struct tm *);
int nanosleep(const struct timespec *, struct timespec *);
size_t strftime(char *, size_t, const char *, const struct tm *);
time_t time(time_t *);
void tzset(void);

#endif
