/* Between the printf entry points, vfmt.c, and the floating point formatters. */
#ifndef _COMPAT_FMT_H_
#define _COMPAT_FMT_H_

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#define FMT_LEFT 01
#define FMT_ZERO 02
#define FMT_PLUS 04
#define FMT_SPACE 010
#define FMT_ALTERNATE 020

/* Where output goes. A null file means a string, with room bytes left including
   the terminator. count is the characters produced, stored or not. */
struct sink {
  FILE *file;
  char *string;
  size_t room;
  int count;
};

enum {
  /* Enough for %f of the largest value at the largest precision. */
  FLOAT_BUFFER = 96,
};

/* A formatted floating point magnitude: the first length characters of text,
   then zeros '0' characters, then the suffix_length characters after them in
   text, an exponent. */
struct float_text {
  char text[FLOAT_BUFFER];
  int length;
  int zeros;
  int suffix_length;
  /* Whether the value is negative. */
  int negative;
};

/* Read a double from args and format it into out. Programs using floating point
   get the fltfmt.c version through fltused, and others the one in nofltfmt.c. */
void __fmt_float(struct float_text *out, va_list *args, int conversion,
                 int precision, int flags);

/* Format args to sink, and return the characters produced. */
int __fmt_format(struct sink *sink, const char *fmt, va_list args);

#endif
