#include <stdio.h>

/* The native stdio.h does not declare printf. */
int printf();

int main(void) {
  printf("hello, world\n");
  return 0;
}
