/* Overlay 2. */
#include <stdlib.h>

#include "overlay.h"

int jump_back(int value) { longjmp(overlay_env, value); }

int call_through(int (*function)(int), int value) { return function(value); }

/* bsearch, in the base, calls compare_ints in overlay 1 and returns here. */
int find_in_table(int key) {
  static const int table[] = {1, 3, 5, 7, 9};
  const int *found = bsearch(&key, table, 5, sizeof table[0], compare_ints);
  return found ? (int)(found - table) : -1;
}
