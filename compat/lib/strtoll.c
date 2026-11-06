#include <ctype.h>
#include <limits.h>
#include <stdlib.h>

static int digit_value(int c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'z') return c - 'a' + 10;
  if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
  return INT_MAX;
}

/* Magnitude of the number at text, saturating, with sign and base handled. */
static unsigned long long parse(const char *text, char **end, int base,
                                int *negative, int *overflow) {
  const char *p = text;
  unsigned long long value = 0;
  int any = 0;
  while (isspace((unsigned char)*p)) p++;
  *negative = *p == '-';
  if (*p == '-' || *p == '+') p++;
  if ((base == 0 || base == 16) && p[0] == '0' &&
      (p[1] == 'x' || p[1] == 'X') && digit_value(p[2]) < 16) {
    p += 2;
    base = 16;
  }
  if (base == 0) base = *p == '0' ? 8 : 10;
  for (; digit_value(*p) < base; p++) {
    const unsigned long long next = value * base + digit_value(*p);
    if (next / base != value) *overflow = 1;
    value = next;
    any = 1;
  }
  if (end != NULL) *end = (char *)(any ? p : text);
  return value;
}

unsigned long long strtoull(const char *text, char **end, int base) {
  int negative;
  int overflow = 0;
  const unsigned long long value = parse(text, end, base, &negative, &overflow);
  if (overflow) return ULLONG_MAX;
  return negative ? -value : value;
}

long long strtoll(const char *text, char **end, int base) {
  int negative;
  int overflow = 0;
  const unsigned long long value = parse(text, end, base, &negative, &overflow);
  if (negative) {
    if (overflow || value > (unsigned long long)LLONG_MAX + 1) return LLONG_MIN;
    return -value;
  }
  if (overflow || value > LLONG_MAX) return LLONG_MAX;
  return value;
}

long long atoll(const char *text) { return strtoll(text, NULL, 10); }
