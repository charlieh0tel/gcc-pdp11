/* Native localeconv returns the full C locale lconv. Native setlocale does not
   take "POSIX"; lib/locale.c replaces it. */
#ifndef _COMPAT_LOCALE_H_
#define _COMPAT_LOCALE_H_

#include_next <locale.h>

/* The native header defines NULL as 0. */
#undef NULL
#define __need_NULL
#include <stddef.h>

#endif
