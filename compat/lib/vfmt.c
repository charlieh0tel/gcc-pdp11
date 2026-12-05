/* The printf engine. Native __svfprintf has no long long or C99 length
   modifiers.

   This file must not use floating point, or every program would pull fltfmt.o
   through fltused. __fmt_float reads the argument itself. */

#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "fmt.h"

enum {
  BYTE_BITS = 8,
  BYTE_MASK = 0377,
  NUMBER_WORDS = 4,
  /* Octal digits of 64 bits. */
  MAX_DIGITS = 22,
  /* Room for a sign and a hexadecimal prefix. */
  PREFIX_BUFFER = 4,
};

enum {
  SIZE_INT,
  SIZE_CHAR,
  SIZE_LONG,
  SIZE_LONG_LONG,
};

/* An integer argument. The first word is the most significant, as in all
   PDP-11 multiword values. */
union number {
  unsigned long long whole;
  unsigned long pair[2];
  unsigned short word[NUMBER_WORDS];
};

static void emit(struct sink *sink, int c) {
  sink->count++;
  if (sink->file != NULL) {
    putc(c, sink->file);
  } else if (sink->room > 1) {
    *sink->string++ = c;
    sink->room--;
  }
}

static void emit_repeated(struct sink *sink, int c, int count) {
  while (count-- > 0) emit(sink, c);
}

/* Emit prefix, zeros, length characters of text, trailing zeros, and the
   suffix_length characters after them, padded to width. */
static void emit_parts(struct sink *sink, const char *prefix, int zeros,
                       const char *text, int length, int trailing,
                       int suffix_length, int width, int flags) {
  int prefix_length = 0;
  while (prefix[prefix_length] != '\0') prefix_length++;
  int padding =
      width - prefix_length - zeros - length - trailing - suffix_length;
  if (!(flags & FMT_LEFT) && !(flags & FMT_ZERO))
    emit_repeated(sink, ' ', padding);
  for (int i = 0; i < prefix_length; i++) emit(sink, prefix[i]);
  if (!(flags & FMT_LEFT) && (flags & FMT_ZERO))
    emit_repeated(sink, '0', padding);
  emit_repeated(sink, '0', zeros);
  for (int i = 0; i < length; i++) emit(sink, text[i]);
  emit_repeated(sink, '0', trailing);
  for (int i = 0; i < suffix_length; i++) emit(sink, text[length + i]);
  if (flags & FMT_LEFT) emit_repeated(sink, ' ', padding);
}

static void emit_field(struct sink *sink, const char *prefix, int zeros,
                       const char *text, int length, int width, int flags) {
  emit_parts(sink, prefix, zeros, text, length, 0, 0, width, flags);
}

/* Write the digits of number, from word first on, backward from end. */
static char *to_digits(union number *number, int first, unsigned int base,
                       int upper, char *end) {
  const char *const names = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  const int base_value = base;
  while (first < NUMBER_WORDS && number->word[first] == 0) first++;
  while (first < NUMBER_WORDS) {
    /* Divide a byte at a time. The base is at most 16, so each dividend fits in
       12 bits, and the signed divide instruction does not need libgcc. */
    int remainder = 0;
    for (int i = first; i < NUMBER_WORDS; i++) {
      const unsigned int word = number->word[i];
      const int high = (remainder << BYTE_BITS) | (word >> BYTE_BITS);
      const int high_quotient = high / base_value;
      const int low = ((high % base_value) << BYTE_BITS) | (word & BYTE_MASK);
      const int low_quotient = low / base_value;
      remainder = low % base_value;
      number->word[i] = ((unsigned int)high_quotient << BYTE_BITS) | low_quotient;
    }
    *--end = names[remainder];
    while (first < NUMBER_WORDS && number->word[first] == 0) first++;
  }
  return end;
}

static void negate(union number *number, int first) {
  unsigned int carry = 1;
  for (int i = NUMBER_WORDS - 1; i >= first; i--) {
    unsigned int word = ~number->word[i] + carry;
    carry = carry && word == 0;
    number->word[i] = word;
  }
}

static const char *sign_prefix(int negative, int flags) {
  if (negative) return "-";
  if (flags & FMT_PLUS) return "+";
  if (flags & FMT_SPACE) return " ";
  return "";
}

static void format_integer(struct sink *sink, va_list *args, int conversion,
                           int size, int flags, int width, int precision) {
  union number number;
  char digits[MAX_DIGITS];
  char *const end = digits + MAX_DIGITS;
  int first = NUMBER_WORDS - 1;
  int negative = 0;
  const int is_signed = conversion == 'd' || conversion == 'i';

  number.whole = 0;
  if (size == SIZE_LONG_LONG) {
    number.whole = va_arg(*args, unsigned long long);
    first = 0;
  } else if (size == SIZE_LONG) {
    number.pair[1] = va_arg(*args, unsigned long);
    first = NUMBER_WORDS - 2;
  } else {
    unsigned int value = va_arg(*args, unsigned int);
    if (size == SIZE_CHAR)
      value = is_signed ? (unsigned int)(signed char)value
                        : (unsigned int)(unsigned char)value;
    number.word[NUMBER_WORDS - 1] = value;
  }
  if (is_signed && (number.word[first] & 0x8000u)) {
    negative = 1;
    negate(&number, first);
  }

  int is_zero = 1;
  for (int i = first; i < NUMBER_WORDS; i++)
    if (number.word[i] != 0) is_zero = 0;

  const unsigned int base = conversion == 'o' ? 8
                            : conversion == 'x' || conversion == 'X' ? 16
                                                                     : 10;
  char *const start = to_digits(&number, first, base, conversion == 'X', end);
  const int length = end - start;

  const char *prefix = is_signed ? sign_prefix(negative, flags) : "";
  if ((flags & FMT_ALTERNATE) && !is_zero) {
    if (conversion == 'x') prefix = "0x";
    if (conversion == 'X') prefix = "0X";
  }
  int zeros = 0;
  if (precision >= 0) {
    flags &= ~FMT_ZERO;
    if (precision > length) zeros = precision - length;
  } else if (is_zero) {
    zeros = 1;
  }
  if ((flags & FMT_ALTERNATE) && conversion == 'o' && zeros == 0 &&
      (length > 0 || precision == 0))
    zeros = 1;
  emit_field(sink, prefix, zeros, start, length, width, flags);
}

static void format_string(struct sink *sink, const char *text, int width,
                          int precision, int flags) {
  int length = 0;
  if (text == NULL) text = "(null)";
  while ((precision < 0 || length < precision) && text[length] != '\0')
    length++;
  emit_field(sink, "", 0, text, length, width, flags & ~FMT_ZERO);
}

/* %ls, in the C locale, where a wide character above UCHAR_MAX has no byte.
   Return 0, or -1 for such a character. */
static int format_wide_string(struct sink *sink, const wchar_t *text,
                              int width, int precision, int flags) {
  int length = 0;
  if (text == NULL) {
    format_string(sink, NULL, width, precision, flags);
    return 0;
  }
  for (; (precision < 0 || length < precision) && text[length] != 0; length++) {
    if ((unsigned int)text[length] > UCHAR_MAX) return -1;
  }
  const int padding = width - length;
  if (!(flags & FMT_LEFT)) emit_repeated(sink, ' ', padding);
  for (int i = 0; i < length; i++) emit(sink, text[i]);
  if (flags & FMT_LEFT) emit_repeated(sink, ' ', padding);
  return 0;
}

int __fmt_format(struct sink *sink, const char *fmt, va_list args) {
  for (; *fmt != '\0'; fmt++) {
    if (*fmt != '%') {
      emit(sink, *fmt);
      continue;
    }
    fmt++;

    int flags = 0;
    for (;; fmt++) {
      if (*fmt == '-') flags |= FMT_LEFT;
      else if (*fmt == '0') flags |= FMT_ZERO;
      else if (*fmt == '+') flags |= FMT_PLUS;
      else if (*fmt == ' ') flags |= FMT_SPACE;
      else if (*fmt == '#') flags |= FMT_ALTERNATE;
      else break;
    }

    int width = 0;
    if (*fmt == '*') {
      width = va_arg(args, int);
      if (width < 0) {
        flags |= FMT_LEFT;
        width = -width;
      }
      fmt++;
    } else {
      while (*fmt >= '0' && *fmt <= '9') width = width * 10 + *fmt++ - '0';
    }
    if (flags & FMT_LEFT) flags &= ~FMT_ZERO;

    int precision = -1;
    if (*fmt == '.') {
      fmt++;
      precision = 0;
      if (*fmt == '*') {
        precision = va_arg(args, int);
        fmt++;
      } else {
        while (*fmt >= '0' && *fmt <= '9')
          precision = precision * 10 + *fmt++ - '0';
      }
    }

    int size = SIZE_INT;
    for (;; fmt++) {
      if (*fmt == 'h') size = fmt[-1] == 'h' ? SIZE_CHAR : SIZE_INT;
      else if (*fmt == 'l') size = fmt[-1] == 'l' ? SIZE_LONG_LONG : SIZE_LONG;
      else if (*fmt == 'j' || *fmt == 'q') size = SIZE_LONG_LONG;
      else if (*fmt != 'z' && *fmt != 't' && *fmt != 'L') break;
    }

    switch (*fmt) {
      case 'd':
      case 'i':
      case 'o':
      case 'u':
      case 'x':
      case 'X':
        format_integer(sink, &args, *fmt, size, flags, width, precision);
        break;
      case 'c': {
        const unsigned int value = va_arg(args, unsigned int);
        /* %lc in the C locale, where a wide character above UCHAR_MAX has no
           byte. */
        if (size == SIZE_LONG && value > UCHAR_MAX) goto invalid;
        const char c = value;
        emit_field(sink, "", 0, &c, 1, width, flags & ~FMT_ZERO);
        break;
      }
      case 's':
        if (size == SIZE_LONG) {
          if (format_wide_string(sink, va_arg(args, const wchar_t *), width,
                                 precision, flags) < 0)
            goto invalid;
        } else {
          format_string(sink, va_arg(args, const char *), width, precision,
                        flags);
        }
        break;
      case 'p':
        flags |= FMT_ALTERNATE;
        format_integer(sink, &args, 'x', SIZE_INT, flags, width, precision);
        break;
      case 'n':
        /* short, size_t, and ptrdiff_t are the size of int. */
        if (size == SIZE_CHAR) *va_arg(args, signed char *) = sink->count;
        else if (size == SIZE_LONG) *va_arg(args, long *) = sink->count;
        else if (size == SIZE_LONG_LONG) *va_arg(args, long long *) = sink->count;
        else *va_arg(args, int *) = sink->count;
        break;
      case 'a':
      case 'A':
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G': {
        struct float_text number;
        char prefix[PREFIX_BUFFER];
        number.negative = 0;
        __fmt_float(&number, &args, *fmt, precision, flags);
        char *end = prefix;
        for (const char *sign = sign_prefix(number.negative, flags); *sign != '\0';)
          *end++ = *sign++;
        if (*fmt == 'a' || *fmt == 'A') {
          *end++ = '0';
          *end++ = *fmt == 'a' ? 'x' : 'X';
        }
        *end = '\0';
        emit_parts(sink, prefix, 0, number.text, number.length, number.zeros,
                   number.suffix_length, width, flags);
        break;
      }
      case '\0':
        return sink->count;
      default:
        emit(sink, *fmt);
        break;
    }
  }
  return sink->count;
invalid:
  errno = EILSEQ;
  return -1;
}
