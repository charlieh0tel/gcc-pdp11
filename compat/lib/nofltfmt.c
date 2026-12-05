/* For programs with no floating point: print a '?', and scan nothing. */

#include "fmt.h"
#include "scan.h"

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

void __scan_float(const char *text, va_list *args, int size) {
  (void)text;
  (void)size;
  (void)va_arg(*args, void *);
}
