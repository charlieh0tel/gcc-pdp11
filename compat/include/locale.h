/* Only the C locale. */
#ifndef _COMPAT_LOCALE_H_
#define _COMPAT_LOCALE_H_

#include <stddef.h>

#define LC_ALL 0
#define LC_COLLATE 1
#define LC_CTYPE 2
#define LC_MONETARY 3
#define LC_NUMERIC 4
#define LC_TIME 5

/* The fields programs read. All others are absent. */
struct lconv {
  char *decimal_point;
  char *thousands_sep;
  char *grouping;
};

char *setlocale(int, const char *);
struct lconv *localeconv(void);

#endif
