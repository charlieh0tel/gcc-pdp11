/* The scanf entry points, in place of native scanf.o, fscanf.o, sscanf.o,
   vscanf.o, and vfscanf.o. Native libc lacks vsscanf. */

#include <stdarg.h>
#include <stdio.h>

#include "scan.h"

int vfscanf(FILE *file, const char *fmt, va_list args) {
  struct source source = {file, NULL, 0};
  return __scan_format(&source, fmt, args);
}

int vsscanf(const char *string, const char *fmt, va_list args) {
  struct source source = {NULL, string, 0};
  return __scan_format(&source, fmt, args);
}

int vscanf(const char *fmt, va_list args) { return vfscanf(stdin, fmt, args); }

int scanf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vfscanf(stdin, fmt, args);
  va_end(args);
  return count;
}

int fscanf(FILE *file, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vfscanf(file, fmt, args);
  va_end(args);
  return count;
}

int sscanf(const char *string, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vsscanf(string, fmt, args);
  va_end(args);
  return count;
}
