/* Functions of the overlay test. overlay_a.c and overlay_b.c each go in their
   own overlay, and overlay_main.c in the base. */
#include <setjmp.h>

extern jmp_buf overlay_env;

int triple_after_jump(int value);
int compare_ints(const void *left, const void *right);
int jump_back(int value);
int find_in_table(int key);
int add_through(int (*function)(int), int value);
int twice(int value);
int (*negate_pointer(void))(int);
int (*twice_pointer(void))(int);
int call_through(int (*function)(int), int value);
