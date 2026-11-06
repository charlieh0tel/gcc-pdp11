/* GCC's <limits.h> has the right values for 16-bit int. Native USHRT_MAX and
   UINT_MAX are decimal constants, which have type long here. */
#ifndef _COMPAT_LIMITS_H_
#define _COMPAT_LIMITS_H_

#include_next <limits.h>

#define NAME_MAX 63
#define OPEN_MAX 30
#define PATH_MAX 256
#define SSIZE_MAX 32767

#endif
