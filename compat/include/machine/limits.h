/* Native <machine/limits.h>, which <limits.h> and <sys/param.h> include, has
   USHRT_MAX and SHRT_MIN as decimal constants, which have type long here. GCC's
   values take the place of all of its <limits.h> names. */
#ifndef _COMPAT_MACHINE_LIMITS_H_
#define _COMPAT_MACHINE_LIMITS_H_

#include_next <machine/limits.h>

#undef CHAR_BIT
#undef SCHAR_MAX
#undef SCHAR_MIN
#undef UCHAR_MAX
#undef CHAR_MAX
#undef CHAR_MIN
#undef USHRT_MAX
#undef SHRT_MAX
#undef SHRT_MIN
#undef UINT_MAX
#undef INT_MAX
#undef INT_MIN
#undef ULONG_MAX
#undef LONG_MAX
#undef LONG_MIN
#define CHAR_BIT __CHAR_BIT__
#define SCHAR_MAX __SCHAR_MAX__
#define SCHAR_MIN (-SCHAR_MAX - 1)
#define UCHAR_MAX (SCHAR_MAX * 2 + 1)
#define CHAR_MAX SCHAR_MAX
#define CHAR_MIN SCHAR_MIN
#define SHRT_MAX __SHRT_MAX__
#define SHRT_MIN (-SHRT_MAX - 1)
#define USHRT_MAX (SHRT_MAX * 2U + 1U)
#define INT_MAX __INT_MAX__
#define INT_MIN (-INT_MAX - 1)
#define UINT_MAX (INT_MAX * 2U + 1U)
#define LONG_MAX __LONG_MAX__
#define LONG_MIN (-LONG_MAX - 1L)
#define ULONG_MAX (LONG_MAX * 2UL + 1UL)

#endif
