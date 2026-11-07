/* The printf entry points that write to a string, in a member of their own so
   that a program writing only to files does not link them. */

#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "fmt.h"

int vsnprintf(char *string, size_t size, const char *fmt, va_list args) {
  struct sink sink = {NULL, string, size, 0};
  const int count = __fmt_format(&sink, fmt, args);
  if (size > 0) *sink.string = '\0';
  return count;
}

int vsprintf(char *string, const char *fmt, va_list args) {
  return vsnprintf(string, SSIZE_MAX, fmt, args);
}

int sprintf(char *string, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vsprintf(string, fmt, args);
  va_end(args);
  return count;
}

int snprintf(char *string, size_t size, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vsnprintf(string, size, fmt, args);
  va_end(args);
  return count;
}
