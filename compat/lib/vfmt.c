/* The printf family. Native _doprnt has no bounded output, count, or C99 length
   modifiers.

   This file must not use floating point, or every program would pull fltfmt.o
   through fltused. __fmt_float reads the argument itself. */

#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "fmt.h"

enum {
  WORD_BITS = 16,
  NUMBER_WORDS = 4,
  /* Octal digits of 64 bits. */
  MAX_DIGITS = 22,
  /* Enough for %f of the largest value at the largest precision. */
  FLOAT_BUFFER = 96,
  UNBUFFERED_TEMP = 128,
};

enum {
  SIZE_INT,
  SIZE_CHAR,
  SIZE_LONG,
  SIZE_LONG_LONG,
};

/* Where output goes. A null file means a string, with room bytes left including
   the terminator. count is the characters produced, stored or not. */
struct sink {
  FILE *file;
  char *string;
  size_t room;
  int count;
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

static void emit_field(struct sink *sink, const char *prefix, int zeros,
                       const char *text, int length, int width, int flags) {
  int prefix_length = 0;
  while (prefix[prefix_length] != '\0') prefix_length++;
  int padding = width - prefix_length - zeros - length;
  if (!(flags & FMT_LEFT) && !(flags & FMT_ZERO))
    emit_repeated(sink, ' ', padding);
  for (int i = 0; i < prefix_length; i++) emit(sink, prefix[i]);
  if (!(flags & FMT_LEFT) && (flags & FMT_ZERO))
    emit_repeated(sink, '0', padding);
  emit_repeated(sink, '0', zeros);
  for (int i = 0; i < length; i++) emit(sink, text[i]);
  if (flags & FMT_LEFT) emit_repeated(sink, ' ', padding);
}

/* Write the digits of number, from word first on, backward from end. */
static char *to_digits(union number *number, int first, unsigned int base,
                       int upper, char *end) {
  const char *const names = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  while (first < NUMBER_WORDS && number->word[first] == 0) first++;
  while (first < NUMBER_WORDS) {
    unsigned int remainder = 0;
    for (int i = first; i < NUMBER_WORDS; i++) {
      unsigned int word = number->word[i];
      unsigned long dividend = ((unsigned long)remainder << WORD_BITS) | word;
      unsigned int quotient = dividend / base;
      /* Fits a word, so the high words of the product do not matter. */
      remainder = word - quotient * base;
      number->word[i] = quotient;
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

static int format(struct sink *sink, const char *fmt, va_list args) {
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
        char c = va_arg(args, int);
        emit_field(sink, "", 0, &c, 1, width, flags & ~FMT_ZERO);
        break;
      }
      case 's':
        format_string(sink, va_arg(args, const char *), width, precision,
                      flags);
        break;
      case 'p':
        flags |= FMT_ALTERNATE;
        format_integer(sink, &args, 'x', SIZE_INT, flags, width, precision);
        break;
      case 'n':
        *va_arg(args, int *) = sink->count;
        break;
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G': {
        char text[FLOAT_BUFFER];
        int negative = 0;
        const int length =
            __fmt_float(text, &args, *fmt, precision, flags, &negative);
        emit_field(sink, sign_prefix(negative, flags), 0, text, length, width,
                   flags);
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
}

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
  const int count = format(&sink, fmt, args);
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

int vsnprintf(char *string, size_t size, const char *fmt, va_list args) {
  struct sink sink = {NULL, string, size, 0};
  const int count = format(&sink, fmt, args);
  if (size > 0) *sink.string = '\0';
  return count;
}

int vsprintf(char *string, const char *fmt, va_list args) {
  return vsnprintf(string, SSIZE_MAX, fmt, args);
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

int sprintf(char *string, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vsprintf(string, fmt, args);
  va_end(args);
  return count;
}

int snprintf(char *string, size_t size, const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const int count = vsnprintf(string, size, fmt, args);
  va_end(args);
  return count;
}
