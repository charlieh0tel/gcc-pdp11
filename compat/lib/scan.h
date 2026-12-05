/* Between the scanf entry points, vscan.c, and the floating point scanners. */
#ifndef _COMPAT_SCAN_H_
#define _COMPAT_SCAN_H_

#include <stdarg.h>
#include <stdio.h>

/* The sizes that length modifiers name. */
enum {
  SCAN_INT,
  SCAN_CHAR,
  SCAN_SHORT,
  SCAN_LONG,
  SCAN_LONG_LONG,
};

/* Where input comes from: a file, or with a null file, a string. count is the
   characters consumed. */
struct source {
  FILE *file;
  const char *string;
  int count;
};

/* Convert text and store it through the next pointer in args, a float * for
   SCAN_INT, or a double * for SCAN_LONG or SCAN_LONG_LONG. Programs using
   floating point get the fltfmt.c version through fltused, and others the one
   in nofltfmt.c. */
void __scan_float(const char *text, va_list *args, int size);

/* Scan source by fmt. Return the conversions assigned, or EOF for end of input
   before the first conversion. */
int __scan_format(struct source *source, const char *fmt, va_list args);

#endif
