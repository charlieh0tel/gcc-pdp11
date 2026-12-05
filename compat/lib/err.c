/* The err family, in place of native err.o, which formats through native
   __svfprintf: no floating point, and no ll. err.o defines all eight. */

#include <err.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The program name, which native crt0 sets. */
extern char *__progname;

/* Print the program name, the message, and if with_error, the text of error. */
static void report(const char *fmt, va_list args, bool with_error, int error) {
  fprintf(stderr, "%s: ", __progname);
  if (fmt != NULL) {
    vfprintf(stderr, fmt, args);
    if (with_error) fputs(": ", stderr);
  }
  if (with_error) fputs(strerror(error), stderr);
  putc('\n', stderr);
}

void vwarn(const char *fmt, va_list args) {
  report(fmt, args, true, errno);
}

void vwarnx(const char *fmt, va_list args) {
  report(fmt, args, false, 0);
}

void verr(int status, const char *fmt, va_list args) {
  vwarn(fmt, args);
  exit(status);
}

void verrx(int status, const char *fmt, va_list args) {
  vwarnx(fmt, args);
  exit(status);
}

void warn(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vwarn(fmt, args);
  va_end(args);
}

void warnx(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  vwarnx(fmt, args);
  va_end(args);
}

void err(int status, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  verr(status, fmt, args);
}

void errx(int status, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  verrx(status, fmt, args);
}
