/* Native <machine/machparam.h> defines ULONG_MAX as 0x7fffffff. */
#ifndef _COMPAT_SYS_PARAM_H_
#define _COMPAT_SYS_PARAM_H_

#include <limits.h>
#include_next <sys/param.h>

#undef ULONG_MAX
#define ULONG_MAX (LONG_MAX * 2UL + 1UL)

#endif
