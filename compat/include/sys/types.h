/* Native <sys/types.h> makes size_t unsigned int, and GCC's is short unsigned int.
   They have the same layout, but the types conflict. */
#ifndef _COMPAT_SYS_TYPES_H_
#define _COMPAT_SYS_TYPES_H_

#include <stddef.h>

#define size_t __native_size_t
#include_next <sys/types.h>
#undef size_t

#endif
