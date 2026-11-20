/* Overlay 1. */
#include "overlay.h"

jmp_buf overlay_env;

static int triple(int value) { return value * 3; }

/* jump_back, in overlay 2, longjmps here, and triple must be mapped again. */
int triple_after_jump(int value) {
  if (setjmp(overlay_env) == 0) {
    jump_back(value);
    return -1;
  }
  return triple(value) + 100;
}

int compare_ints(const void *left, const void *right) {
  return *(const int *)left - *(const int *)right;
}

int add_through(int (*function)(int), int value) {
  if (function == jump_back) return -1;
  return function(value) + 1;
}
