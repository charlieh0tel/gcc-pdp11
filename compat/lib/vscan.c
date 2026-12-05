/* The scanf engine, in place of native __svfscanf, which stores %hhd as an int
   and %lld as a long, and has no j, z, or t. Floating point conversions go
   through __scan_float, which fltfmt.c and nofltfmt.c define.

   This file must not use floating point, or every program would pull fltfmt.o
   through fltused. */

#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "scan.h"

enum {
  /* Bytes in a scanset, one bit for each character. */
  SET_BYTES = (UCHAR_MAX + 1) / CHAR_BIT,
};

static int get(struct source *source) {
  int c;
  if (source->file != NULL) {
    c = getc(source->file);
  } else {
    c = *source->string != '\0' ? (unsigned char)*source->string++ : EOF;
  }
  if (c != EOF) source->count++;
  return c;
}

static void unget(struct source *source, int c) {
  if (c == EOF) return;
  source->count--;
  if (source->file != NULL) ungetc(c, source->file);
  else source->string--;
}

/* Skip white space, and return the next character, which is not consumed. */
static int skip_space(struct source *source) {
  int c;
  while ((c = get(source)) != EOF && isspace(c)) continue;
  unget(source, c);
  return c;
}

static int digit_value(int c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'z') return c - 'a' + 10;
  if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
  return INT_MAX;
}

/* Read the text of an integer in base, or base 0 for C prefixes, into text of
   room bytes, at most width characters. Return its length, or 0 if it is not
   a number, as "0x" with no digit after it is not. Zeros after a leading zero
   are dropped, so any number that does not fit room overflows. */
static int read_integer(struct source *source, char *text, int room, int width,
                        int base) {
  int length = 0;
  int used = 0;
  int digits = 0;
  int c = get(source);
  if ((c == '-' || c == '+') && used < width) {
    text[length++] = c;
    used++;
    c = get(source);
  }
  if (c == '0' && used < width && (base == 0 || base == 16)) {
    text[length++] = c;
    used++;
    digits = 1;
    c = get(source);
    if ((c == 'x' || c == 'X') && used < width) {
      text[length++] = c;
      used++;
      digits = 0;
      base = 16;
      c = get(source);
    } else if (base == 0) {
      base = 8;
    }
  }
  if (base == 0) base = 10;
  int significant = 0;
  for (; used < width && digit_value(c) < base; c = get(source)) {
    used++;
    digits = 1;
    if (c == '0' && !significant) continue;
    significant = 1;
    if (length < room - 1) text[length++] = c;
  }
  unget(source, c);
  /* All zeros: one is enough. */
  if (digits && !significant) text[length++] = '0';
  text[length] = '\0';
  return digits ? length : 0;
}

/* Read the text of a floating point number into text of room bytes. Return its
   length, or 0 if it is not a number, as "1e" with no exponent digit is not. */
static int read_float(struct source *source, char *text, int room, int width) {
  int length = 0;
  int digits = 0;
  int c = get(source);
#define TAKE()                                    \
  do {                                            \
    if (length < room - 1) text[length] = c;      \
    length++;                                     \
    c = get(source);                              \
  } while (0)
  if ((c == '-' || c == '+') && length < width) TAKE();
  for (; length < width && isdigit(c); digits = 1) TAKE();
  if (c == '.' && length < width) {
    TAKE();
    for (; length < width && isdigit(c); digits = 1) TAKE();
  }
  if (digits && (c == 'e' || c == 'E') && length < width) {
    TAKE();
    if ((c == '-' || c == '+') && length < width) TAKE();
    digits = 0;
    for (; length < width && isdigit(c); digits = 1) TAKE();
  }
#undef TAKE
  unget(source, c);
  if (length >= room) length = room - 1;
  text[length] = '\0';
  return digits ? length : 0;
}

static void store_integer(va_list *args, int size, unsigned long long value) {
  switch (size) {
    case SCAN_CHAR:
      *va_arg(*args, signed char *) = value;
      break;
    case SCAN_SHORT:
      *va_arg(*args, short *) = value;
      break;
    case SCAN_LONG:
      *va_arg(*args, long *) = value;
      break;
    case SCAN_LONG_LONG:
      *va_arg(*args, long long *) = value;
      break;
    default:
      *va_arg(*args, int *) = value;
      break;
  }
}

/* Parse the scanset after "%[" into set, and return the format after it. */
static const char *parse_set(const char *fmt, unsigned char *set) {
  int invert = 0;
  for (int i = 0; i < SET_BYTES; i++) set[i] = 0;
  if (*fmt == '^') {
    invert = 1;
    fmt++;
  }
  /* A ']' first is in the set. */
  if (*fmt == ']') {
    set[']' / CHAR_BIT] |= 1 << (']' % CHAR_BIT);
    fmt++;
  }
  for (; *fmt != '\0' && *fmt != ']'; fmt++) {
    int first = (unsigned char)*fmt;
    int last = first;
    if (fmt[1] == '-' && fmt[2] != ']' && fmt[2] != '\0' &&
        (unsigned char)fmt[2] >= first) {
      last = (unsigned char)fmt[2];
      fmt += 2;
    }
    for (int c = first; c <= last; c++) set[c / CHAR_BIT] |= 1 << (c % CHAR_BIT);
  }
  if (invert) {
    for (int i = 0; i < SET_BYTES; i++) set[i] = ~set[i];
  }
  return *fmt == ']' ? fmt + 1 : fmt;
}

/* __scan_format, with the arguments through a pointer. */
static int scan(struct source *source, const char *fmt, va_list *arguments) {
  /* Room for the text of any integer, with C prefix and sign, or a double. */
  char text[80];
  unsigned char set[SET_BYTES];
  int assigned = 0;
  int converted = 0;
  for (; *fmt != '\0'; fmt++) {
    if (isspace((unsigned char)*fmt)) {
      skip_space(source);
      continue;
    }
    if (*fmt != '%' || fmt[1] == '%') {
      if (*fmt == '%') {
        fmt++;
        skip_space(source);
      }
      const int c = get(source);
      if (c == (unsigned char)*fmt) continue;
      unget(source, c);
      if (c == EOF && !converted) return EOF;
      return assigned;
    }
    fmt++;

    int suppress = 0;
    if (*fmt == '*') {
      suppress = 1;
      fmt++;
    }
    int width = 0;
    while (isdigit((unsigned char)*fmt)) width = width * 10 + *fmt++ - '0';
    if (width == 0) width = INT_MAX;

    int size = SCAN_INT;
    if (*fmt == 'h') {
      size = fmt[1] == 'h' ? SCAN_CHAR : SCAN_SHORT;
      fmt += size == SCAN_CHAR ? 2 : 1;
    } else if (*fmt == 'l') {
      size = fmt[1] == 'l' ? SCAN_LONG_LONG : SCAN_LONG;
      fmt += size == SCAN_LONG_LONG ? 2 : 1;
    } else if (*fmt == 'j' || *fmt == 'q') {
      size = SCAN_LONG_LONG;
      fmt++;
    } else if (*fmt == 'z' || *fmt == 't') {
      /* size_t and ptrdiff_t are the size of int. */
      fmt++;
    } else if (*fmt == 'L') {
      size = SCAN_LONG_LONG;
      fmt++;
    }

    const int conversion = *fmt;
    if (conversion == 'n') {
      if (!suppress) store_integer(arguments, size, source->count);
      continue;
    }
    if (conversion != 'c' && conversion != '[' && skip_space(source) == EOF)
      return converted ? assigned : EOF;

    switch (conversion) {
      case 'c': {
        if (width == INT_MAX) width = 1;
        char *out = suppress ? NULL : va_arg(*arguments, char *);
        int count = 0;
        int c;
        while (count < width && (c = get(source)) != EOF) {
          if (out != NULL) out[count] = c;
          count++;
        }
        /* Fewer than width characters is an input failure. */
        if (count < width) return converted ? assigned : EOF;
        break;
      }
      case 's':
      case '[': {
        if (conversion == '[') {
          fmt = parse_set(fmt + 1, set) - 1;
        } else {
          for (int i = 0; i < SET_BYTES; i++) set[i] = 0xff;
          for (int c = 0; c <= UCHAR_MAX; c++) {
            if (isspace(c)) set[c / CHAR_BIT] &= ~(1 << (c % CHAR_BIT));
          }
        }
        char *out = suppress ? NULL : va_arg(*arguments, char *);
        int count = 0;
        int c = EOF;
        while (count < width && (c = get(source)) != EOF &&
               (set[c / CHAR_BIT] & (1 << (c % CHAR_BIT)))) {
          if (out != NULL) out[count] = c;
          count++;
        }
        if (count < width) unget(source, c);
        if (count == 0) return c == EOF && !converted ? EOF : assigned;
        if (out != NULL) out[count] = '\0';
        break;
      }
      case 'd':
      case 'i':
      case 'u':
      case 'o':
      case 'x':
      case 'X':
      case 'p': {
        const int base = conversion == 'd' || conversion == 'u' ? 10
                         : conversion == 'i'                    ? 0
                         : conversion == 'o'                    ? 8
                                                                : 16;
        if (read_integer(source, text, sizeof text, width, base) == 0)
          return assigned;
        if (suppress) break;
        if (conversion == 'p') {
          *va_arg(*arguments, void **) = (void *)(uintptr_t)strtoul(text, NULL, 16);
        } else if (conversion == 'd' || conversion == 'i') {
          store_integer(arguments, size, strtoll(text, NULL, base));
        } else {
          store_integer(arguments, size, strtoull(text, NULL, base));
        }
        break;
      }
      case 'a':
      case 'A':
      case 'e':
      case 'E':
      case 'f':
      case 'F':
      case 'g':
      case 'G':
        if (read_float(source, text, sizeof text, width) == 0) return assigned;
        if (!suppress) __scan_float(text, arguments, size);
        break;
      default:
        return assigned;
    }
    converted = 1;
    if (!suppress) assigned++;
  }
  return assigned;
}

int __scan_format(struct source *source, const char *fmt, va_list args) {
  /* A copy, so that its address can be passed down. */
  va_list copy;
  va_copy(copy, args);
  const int result = scan(source, fmt, &copy);
  va_end(copy);
  return result;
}
