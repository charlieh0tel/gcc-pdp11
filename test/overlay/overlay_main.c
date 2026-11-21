/* Prints "overlay: ok" if calls between the base and two overlays work. */
#include <stdio.h>

#include "overlay.h"

static int failures;

static void check(const char *name, int got, int expected) {
  if (got != expected) {
    printf("FAIL %s: got %d, expected %d\n", name, got, expected);
    failures++;
  }
}

int main(void) {
  check("longjmp into the other overlay", triple_after_jump(5), 115);
  check("bsearch calling the other overlay", find_in_table(7), 3);
  check("pointer to an overlay function", add_through(jump_back, 0), -1);
  check("pointer from the base", add_through(find_in_table, 9), 5);
  check("static function from the other overlay", call_through(negate_pointer(), 4), -4);
  check("same-file pointer from the other overlay", call_through(twice_pointer(), 4), 8);
  check("same-file pointer equals stub", twice_pointer() == twice, 1);
  if (failures == 0) printf("overlay: ok\n");
  return failures != 0;
}
