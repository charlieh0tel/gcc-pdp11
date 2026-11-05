/* Bit-field accessors for math_main.c, in a separate file so that reads and
   writes happen at run time and are compared with static initializers. */

#include "bitfield.h"

long get_s32b(p) struct s32 *p; { return p->b; }
void set_s32b(p, v) struct s32 *p; long v; { p->b = v; }
unsigned long get_u32b(p) struct u32 *p; { return p->b; }
void set_u32b(p, v) struct u32 *p; unsigned long v; { p->b = v; }
unsigned long get_w20a(p) struct w20 *p; { return p->a; }
void set_w20a(p, v) struct w20 *p; unsigned long v; { p->a = v; }
long long get_l52b(p) struct l52 *p; { return p->b; }
void set_l52b(p, v) struct l52 *p; long long v; { p->b = v; }
unsigned long long get_l40b(p) struct l40 *p; { return p->b; }
void set_l40b(p, v) struct l40 *p; unsigned long long v; { p->b = v; }
