/* A program with no floating point, to check that %f output and input are not
   linked. */

#include <stdio.h>

int main(void) {
  int value = 0;
  if (sscanf("7", "%d", &value) != 1 || value != 7) return 1;
  printf("compat: %s\n", "ok");
  return 0;
}
