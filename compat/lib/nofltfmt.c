/* For programs with no floating point: print a '?', and scan nothing. */

#include "fmt.h"
#include "scan.h"

void __fmt_float(struct float_text *out, va_list *args, int conversion,
                 int precision, int flags) {
  (void)conversion;
  (void)precision;
  (void)flags;
  (void)va_arg(*args, long long);
  out->text[0] = '?';
  out->length = 1;
  out->zeros = 0;
  out->suffix_length = 0;
}

void __scan_float(const char *text, va_list *args, int size) {
  (void)text;
  (void)size;
  (void)va_arg(*args, void *);
}
