#include <stdlib.h>
#include <string.h>
#include <unistd.h>

long labs(long value) { return value < 0 ? -value : value; }
long long llabs(long long value) { return value < 0 ? -value : value; }

div_t div(int numerator, int denominator) {
  div_t result = {numerator / denominator, numerator % denominator};
  return result;
}

ldiv_t ldiv(long numerator, long denominator) {
  ldiv_t result = {numerator / denominator, numerator % denominator};
  return result;
}

lldiv_t lldiv(long long numerator, long long denominator) {
  lldiv_t result = {numerator / denominator, numerator % denominator};
  return result;
}

void *bsearch(const void *key, const void *base, size_t count, size_t size,
              int (*compare)(const void *, const void *)) {
  const char *low = base;
  while (count > 0) {
    const char *const middle = low + (count / 2) * size;
    const int order = compare(key, middle);
    if (order == 0) return (void *)middle;
    if (order > 0) {
      low = middle + size;
      count--;
    }
    count /= 2;
  }
  return NULL;
}

void *reallocarray(void *pointer, size_t count, size_t size) {
  if (size != 0 && count > (size_t)-1 / size) return NULL;
  return realloc(pointer, count * size);
}

/* Native setenv copies, so a later change to the string is not seen. */
int putenv(char *assignment) {
  char *const equals = strchr(assignment, '=');
  if (equals == NULL) {
    unsetenv(assignment);
    return 0;
  }
  *equals = '\0';
  const int result = setenv(assignment, equals + 1, 1);
  *equals = '=';
  return result;
}
