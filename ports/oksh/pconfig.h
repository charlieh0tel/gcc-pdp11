/* oksh pconfig.h for 2.11BSD with the compat headers and library. Replaces the
   one configure --no-thanks writes. */

#ifndef __dead
#define __dead __attribute__((__noreturn__))
#endif

#define HAVE_ASPRINTF
#define NO_CURSES
#define HAVE_REALLOCARRAY
#define HAVE_STRLCAT
#define HAVE_STRLCPY
#define HAVE_TIMERCLEAR
#define _PATH_DEFPATH "/usr/ucb:/bin:/usr/bin:/usr/local"
