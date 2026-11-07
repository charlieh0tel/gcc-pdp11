/* The printf entry points that write to a file. */

#include <stdarg.h>
#include <stdio.h>

#include "fmt.h"

enum { UNBUFFERED_TEMP = 128 };

int vfprintf(FILE *file, const char *fmt, va_list args) {
  char temporary[UNBUFFERED_TEMP];
  struct sink sink = {file, NULL, 0, 0};
  const int unbuffered = file->_flag & _IONBF;
  /* One write per character would be slow on a terminal, so as native _doprnt's
     callers do, buffer for this call. */
  if (unbuffered) {
    file->_flag &= ~_IONBF;
    file->_ptr = file->_base = temporary;
    file->_bufsiz = sizeof temporary;
  }
  const int count = __fmt_format(&sink, fmt, args);
  if (unbuffered) {
    fflush(file);
    file->_flag |= _IONBF;
    file->_base = NULL;
    file->_bufsiz = 0;
    file->_cnt = 0;
  }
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
