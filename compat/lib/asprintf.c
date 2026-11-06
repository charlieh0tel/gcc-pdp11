#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

int vasprintf(char **result, const char *fmt, va_list args) {
  va_list measure;
  va_copy(measure, args);
  const int length = vsnprintf(NULL, 0, fmt, measure);
  va_end(measure);
  if (length < 0) return -1;
  *result = malloc((size_t)length + 1);
  if (*result == NULL) return -1;
  return vsnprintf(*result, (size_t)length + 1, fmt, args);
}

int asprintf(char **result, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vasprintf(result, fmt, args);
  va_end(args);
  return count;
}
