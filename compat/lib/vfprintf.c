/* The printf entry points that write to a file. */

#include <stdarg.h>
#include <stdio.h>

#include "fmt.h"

enum { UNBUFFERED_TEMP = 128 };

int vfprintf(FILE *file, const char *fmt, va_list args) {
  /* One write per character would be slow on a terminal, so as native
     __svfprintf does, format a short result for an unbuffered file to a buffer
     and write it at once. */
  if (file->_flags & __SNBF) {
    char temporary[UNBUFFERED_TEMP];
    struct sink buffer = {NULL, temporary, sizeof temporary, 0};
    va_list copy;
    va_copy(copy, args);
    const int count = __fmt_format(&buffer, fmt, copy);
    va_end(copy);
    /* A count past INT_MAX wraps negative. Format it again, to the file. */
    if (count >= 0 && count < (int)sizeof temporary) {
      if (fwrite(temporary, 1, count, file) != (size_t)count) return -1;
      return ferror(file) ? -1 : count;
    }
  }
  struct sink sink = {file, NULL, 0, 0};
  const int count = __fmt_format(&sink, fmt, args);
  return ferror(file) ? -1 : count;
}

int vprintf(const char *fmt, va_list args) {
  return vfprintf(stdout, fmt, args);
}

int printf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vfprintf(stdout, fmt, args);
  va_end(args);
  return count;
}

int fprintf(FILE *file, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vfprintf(file, fmt, args);
  va_end(args);
  return count;
}
