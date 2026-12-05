/* Floating point output, over native ecvt and fcvt. GCC references fltused in
   any file with floating point, which pulls this file ahead of nofltfmt.c. The
   native F and D formats have no infinity or NaN. */

#include "fmt.h"
#include "scan.h"

/* With 39 integer digits and a point, this fits the vfmt.c buffer. */
enum { MAX_PRECISION = 40, DEFAULT_PRECISION = 6 };

__asm__(".globl fltused\nfltused:\n");

extern char *ecvt(double, int, int *, int *);
extern char *fcvt(double, int, int *, int *);
extern double atof(const char *);

static char *copy_digits(char *out, const char *digits, int count) {
  /* ecvt and fcvt can return fewer digits than asked for. */
  while (count-- > 0) *out++ = *digits != '\0' ? *digits++ : '0';
  return out;
}

static int string_length(const char *s) {
  int length = 0;
  while (s[length] != '\0') length++;
  return length;
}

static char *format_fixed(char *out, double value, int precision, int flags) {
  int point;
  int sign;
  const char *digits = fcvt(value, precision, &point, &sign);
  if (point > 0) {
    int whole = string_length(digits);
    if (whole > point) whole = point;
    out = copy_digits(out, digits, point);
    digits += whole;
  } else {
    *out++ = '0';
  }
  if (precision > 0 || (flags & FMT_ALTERNATE)) *out++ = '.';
  int zeros = 0;
  if (point < 0) {
    zeros = -point;
    if (zeros > precision) zeros = precision;
    for (int i = 0; i < zeros; i++) *out++ = '0';
  }
  return copy_digits(out, digits, precision - zeros);
}

static char *format_exponent(char *out, double value, int precision, int upper,
                             int flags) {
  int point;
  int sign;
  const char *digits = ecvt(value, precision + 1, &point, &sign);
  int exponent = value == 0 ? 0 : point - 1;
  *out++ = *digits != '\0' ? *digits++ : '0';
  if (precision > 0 || (flags & FMT_ALTERNATE)) *out++ = '.';
  out = copy_digits(out, digits, precision);
  *out++ = upper ? 'E' : 'e';
  if (exponent < 0) {
    *out++ = '-';
    exponent = -exponent;
  } else {
    *out++ = '+';
  }
  *out++ = '0' + exponent / 10;
  *out++ = '0' + exponent % 10;
  return out;
}

/* Remove trailing fractional zeros, keeping any exponent. */
static char *strip_zeros(char *text, char *end) {
  char *mantissa_end = text;
  while (mantissa_end < end && *mantissa_end != 'e' && *mantissa_end != 'E')
    mantissa_end++;
  char *point = text;
  while (point < mantissa_end && *point != '.') point++;
  if (point == mantissa_end) return end;
  char *last = mantissa_end;
  while (last > point + 1 && last[-1] == '0') last--;
  if (last == point + 1) last = point;
  const int moved = end - mantissa_end;
  for (int i = 0; i < moved; i++) last[i] = mantissa_end[i];
  return last + moved;
}

static char *format_general(char *out, double value, int precision, int upper,
                            int flags) {
  int point;
  int sign;
  if (precision == 0) precision = 1;
  (void)ecvt(value, precision, &point, &sign);
  const int exponent = value == 0 ? 0 : point - 1;
  char *const start = out;
  if (exponent >= -4 && exponent < precision)
    out = format_fixed(out, value, precision - 1 - exponent, flags);
  else
    out = format_exponent(out, value, precision - 1, upper, flags);
  return (flags & FMT_ALTERNATE) ? out : strip_zeros(start, out);
}

int __fmt_float(char *text, va_list *args, int conversion, int precision,
                int flags, int *negative) {
  double value = va_arg(*args, double);
  char *end = text;
  if (value < 0) {
    *negative = 1;
    value = -value;
  }
  if (precision < 0) precision = DEFAULT_PRECISION;
  if (precision > MAX_PRECISION) precision = MAX_PRECISION;
  switch (conversion) {
    case 'e':
    case 'E':
      end = format_exponent(text, value, precision, conversion == 'E', flags);
      break;
    case 'g':
    case 'G':
      end = format_general(text, value, precision, conversion == 'G', flags);
      break;
    default:
      end = format_fixed(text, value, precision, flags);
      break;
  }
  return end - text;
}

void __scan_float(const char *text, va_list *args, int size) {
  const double value = atof(text);
  if (size == SCAN_LONG || size == SCAN_LONG_LONG) *va_arg(*args, double *) = value;
  else *va_arg(*args, float *) = value;
}
