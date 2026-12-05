/* Floating point output, over native ecvt and fcvt. GCC references fltused in
   any file with floating point, which pulls this file ahead of nofltfmt.c. The
   native F and D formats have no infinity or NaN. */

#include "fmt.h"
#include "scan.h"

enum {
  /* With 39 integer digits and a point, this fits FLOAT_BUFFER. Digits past it
     are zeros, past the 17 that a double holds. */
  MAX_PRECISION = 40,
  DEFAULT_PRECISION = 6,
  /* Hexadecimal digits of the fraction after the hidden bit, and the bits in
     each. */
  HEX_DIGITS = 14,
  HEX_BITS = 4,
  /* Bits of the fraction in the first word of a double. */
  FIRST_FRACTION_BITS = 7,
  EXPONENT_MASK = 0377,
  /* The exponent field of 2 to the 0, as a 1 before the point. */
  EXPONENT_BIAS = 129,
  WORD_BITS = 16,
};

/* The words of a double, most significant first: sign, 8 exponent bits, and 55
   fraction bits after a hidden 1. */
union double_words {
  double value;
  unsigned short word[4];
};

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

/* The digits of %a of value, with precision hexadecimal digits, or all without
   trailing zeros if it is negative. Set *zeros to the digits past HEX_DIGITS,
   and *exponent to the binary exponent. */
static char *format_hex(char *out, double value, int precision, int upper,
                        int flags, int *zeros, int *exponent) {
  const char *const names = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  const union double_words bits = {value};
  const int field = (bits.word[0] >> FIRST_FRACTION_BITS) & EXPONENT_MASK;
  /* The hidden bit and the fraction, with a 0 bit after it to fill the last
     digit. The hardware reads a zero exponent field as zero. */
  unsigned long long mantissa = 0;
  *exponent = 0;
  if (field != 0) {
    mantissa = (unsigned long long)1 << (HEX_DIGITS * HEX_BITS);
    mantissa |=
        (unsigned long long)(bits.word[0] & ((1u << FIRST_FRACTION_BITS) - 1))
        << (3 * WORD_BITS + 1);
    mantissa |= (unsigned long long)bits.word[1] << (2 * WORD_BITS + 1);
    mantissa |= (unsigned long long)bits.word[2] << (WORD_BITS + 1);
    mantissa |= (unsigned long long)bits.word[3] << 1;
    *exponent = field - EXPONENT_BIAS;
  }
  int digits = HEX_DIGITS;
  *zeros = 0;
  if (precision > HEX_DIGITS) {
    *zeros = precision - HEX_DIGITS;
  } else if (precision >= 0) {
    /* Round to nearest, ties to even. */
    const int dropped = (HEX_DIGITS - precision) * HEX_BITS;
    if (dropped > 0) {
      const unsigned long long half = 1ULL << (dropped - 1);
      const unsigned long long rest = mantissa & ((half << 1) - 1);
      mantissa >>= dropped;
      /* A carry makes the first digit 2, as in glibc. */
      if (rest > half || (rest == half && (mantissa & 1))) mantissa++;
    }
    digits = precision;
  } else {
    while (digits > 0 && (mantissa & ((1u << HEX_BITS) - 1)) == 0) {
      mantissa >>= HEX_BITS;
      digits--;
    }
  }
  *out++ = names[mantissa >> (digits * HEX_BITS)];
  if (digits > 0 || *zeros > 0 || (flags & FMT_ALTERNATE)) *out++ = '.';
  for (int i = digits - 1; i >= 0; i--)
    *out++ = names[(mantissa >> (i * HEX_BITS)) & ((1u << HEX_BITS) - 1)];
  return out;
}

/* Append to out the binary exponent of %a, and return the end. */
static char *format_binary_exponent(char *out, int exponent, int upper) {
  char digits[4];
  int count = 0;
  *out++ = upper ? 'P' : 'p';
  *out++ = exponent < 0 ? '-' : '+';
  if (exponent < 0) exponent = -exponent;
  do {
    digits[count++] = '0' + exponent % 10;
    exponent /= 10;
  } while (exponent != 0);
  while (count > 0) *out++ = digits[--count];
  return out;
}

void __fmt_float(struct float_text *out, va_list *args, int conversion,
                 int precision, int flags) {
  double value = va_arg(*args, double);
  char *const text = out->text;
  char *end;
  out->zeros = 0;
  if (value < 0) {
    out->negative = 1;
    value = -value;
  }
  if (conversion == 'a' || conversion == 'A') {
    int exponent;
    end = format_hex(text, value, precision, conversion == 'A', flags,
                     &out->zeros, &exponent);
    out->length = end - text;
    end = format_binary_exponent(end, exponent, conversion == 'A');
    out->suffix_length = end - text - out->length;
    return;
  }
  if (precision < 0) precision = DEFAULT_PRECISION;
  /* Zeros past MAX_PRECISION, unless %g removes them. */
  if (precision > MAX_PRECISION) {
    if ((conversion != 'g' && conversion != 'G') || (flags & FMT_ALTERNATE))
      out->zeros = precision - MAX_PRECISION;
    precision = MAX_PRECISION;
  }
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
  /* The zeros go before any exponent. */
  char *mantissa_end = text;
  while (mantissa_end < end && *mantissa_end != 'e' && *mantissa_end != 'E')
    mantissa_end++;
  out->length = mantissa_end - text;
  out->suffix_length = end - mantissa_end;
}

void __scan_float(const char *text, va_list *args, int size) {
  const double value = atof(text);
  if (size == SCAN_LONG || size == SCAN_LONG_LONG) *va_arg(*args, double *) = value;
  else *va_arg(*args, float *) = value;
}
