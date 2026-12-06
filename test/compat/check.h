/* Checks for the compat test programs. Each check prints only on failure, and
   print_result, run by atexit, prints the final line. */
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>
#include <string.h>

/* The checks that failed. */
static int failures;

static void fail(const char *name, const char *detail) {
  printf("FAIL %s: %s\n", name, detail);
  failures++;
}

static void check(const char *name, int condition) {
  if (!condition) fail(name, "false");
}

static inline void check_format(const char *expected, int count, const char *actual) {
  if (strcmp(expected, actual) != 0) fail(expected, actual);
  if (count != (int)strlen(expected)) fail(expected, "count");
}

#define FORMAT(expected, ...)                             \
  do {                                                    \
    char text[128];                                       \
    int count = snprintf(text, sizeof text, __VA_ARGS__); \
    check_format(expected, count, text);                  \
  } while (0)

static void print_result(void) {
  if (failures == 0)
    printf("compat: ok\n");
  else
    printf("compat: %d failed\n", failures);
}

#endif
