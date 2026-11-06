#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void __compat_assert(const char *file, int line, const char *expression) {
  fprintf(stderr, "%s:%d: assertion failed: %s\n", file, line, expression);
  abort();
}
