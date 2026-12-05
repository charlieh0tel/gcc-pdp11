/* Checks for the compat test programs. Each check prints only on failure, and
   print_result, run by atexit, prints the final line. */
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>

/* The checks that failed. */
static int failures;

static void fail(const char *name, const char *detail) {
  printf("FAIL %s: %s\n", name, detail);
  failures++;
}

static void check(const char *name, int condition) {
  if (!condition) fail(name, "false");
}

static void print_result(void) {
  if (failures == 0)
    printf("compat: ok\n");
  else
    printf("compat: %d failed\n", failures);
}

#endif
