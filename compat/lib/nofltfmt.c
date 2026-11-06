/* For programs with no floating point. As native _doprnt does, print a '?'. */

#include "fmt.h"

int __fmt_float(char *text, va_list *args, int conversion, int precision,
                int flags, int *negative) {
  (void)conversion;
  (void)precision;
  (void)flags;
  (void)negative;
  (void)va_arg(*args, long long);
  text[0] = '?';
  return 1;
}
