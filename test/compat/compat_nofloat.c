/* A program with no floating point, to check that %f output is not linked. */

#include <stdio.h>

int main(void) {
  printf("compat: %s\n", "ok");
  return 0;
}
