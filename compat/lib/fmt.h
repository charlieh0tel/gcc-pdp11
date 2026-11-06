/* Between vfmt.c and the floating point formatters. */
#ifndef _COMPAT_FMT_H_
#define _COMPAT_FMT_H_

#include <stdarg.h>

#define FMT_LEFT 01
#define FMT_ZERO 02
#define FMT_PLUS 04
#define FMT_SPACE 010
#define FMT_ALTERNATE 020

/* Read a double from args and format its magnitude into text. Set *negative, and
   return the length. Programs using floating point get the fltfmt.c version
   through fltused, and others the one in nofltfmt.c. */
int __fmt_float(char *text, va_list *args, int conversion, int precision,
                int flags, int *negative);

#endif
