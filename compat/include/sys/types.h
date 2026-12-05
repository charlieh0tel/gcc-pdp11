/* Native <sys/types.h> makes size_t unsigned int, and GCC's is short unsigned int.
   They have the same layout, but the types conflict. */
#ifndef _COMPAT_SYS_TYPES_H_
#define _COMPAT_SYS_TYPES_H_

#include <stddef.h>

/* Native sys/types.h includes sys/select.h, which includes strings.h. Include it
   first, so that it does not see size_t renamed. */
#include <strings.h>

#define size_t __native_size_t
#include_next <sys/types.h>
#undef size_t

/* Native has no useconds_t. It holds up to 1000000. */
typedef unsigned long useconds_t;

/* Native headers that include this one use restrict, a keyword only from C99. */
#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 199901L
#define restrict __restrict
#endif

#endif
