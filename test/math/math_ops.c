/* Operations for math_main.c, in a separate file so that calls with constant
   arguments cannot be inlined and folded. GCC only: uses long long. */

int s_lt(a, b) long a, b; { return a < b; }
int s_le(a, b) long a, b; { return a <= b; }
int s_gt(a, b) long a, b; { return a > b; }
int s_ge(a, b) long a, b; { return a >= b; }
int s_eq(a, b) long a, b; { return a == b; }
int u_lt(a, b) unsigned long a, b; { return a < b; }
int u_le(a, b) unsigned long a, b; { return a <= b; }
int u_gt(a, b) unsigned long a, b; { return a > b; }
int u_ge(a, b) unsigned long a, b; { return a >= b; }
int sl_lt(a, b) long long a, b; { return a < b; }
int sl_ge(a, b) long long a, b; { return a >= b; }
int sl_gt(a, b) long long a, b; { return a > b; }
int sl_le(a, b) long long a, b; { return a <= b; }
int ul_lt(a, b) unsigned long long a, b; { return a < b; }
int ul_ge(a, b) unsigned long long a, b; { return a >= b; }
int ul_gt(a, b) unsigned long long a, b; { return a > b; }
int ul_le(a, b) unsigned long long a, b; { return a <= b; }

/* Branches rather than stored results, in case the two generate differently. */
int br_lt(a, b) long a, b; { if (a < b) return 1; return 0; }
int br_ge(a, b) long a, b; { if (a >= b) return 1; return 0; }
int zero_lt(a) long a; { return a < 0; }
int zero_gt(a) long a; { return a > 0; }
int zero_le(a) long a; { return a <= 0; }
int zero_ge(a) long a; { return a >= 0; }

long l_mul(a, b) long a, b; { return a * b; }
long l_div(a, b) long a, b; { return a / b; }
long l_mod(a, b) long a, b; { return a % b; }
long wide_mul(a, b) int a, b; { return (long)a * (long)b; }
long const_mul(a) long a; { return a * 1000L; }
unsigned long ul_mul(a, b) unsigned long a, b; { return a * b; }
unsigned long ul_div(a, b) unsigned long a, b; { return a / b; }
unsigned long ul_mod(a, b) unsigned long a, b; { return a % b; }
long long ll_mul(a, b) long long a, b; { return a * b; }
long long ll_div(a, b) long long a, b; { return a / b; }
long long ll_mod(a, b) long long a, b; { return a % b; }
long l_shl(a, n) long a; int n; { return a << n; }
long l_sar(a, n) long a; int n; { return a >> n; }
unsigned long ul_shr(a, n) unsigned long a; int n; { return a >> n; }
unsigned u_shr(a, n) unsigned a; int n; { return a >> n; }
int i_sar(a, n) int a, n; { return a >> n; }
int i_shl(a, n) int a, n; { return a << n; }
long l_load(p) long **p; { return **p; }
long long ll_load(p) long long **p; { return **p; }
unsigned char c_shr(c, n) unsigned char c; int n; { return (unsigned char)c >> n; }
int c_sar(c, n) char c; int n; { return (char)c >> n; }
/* Compilers turn this into a bit test: only 12, 15, and 17 return 0. */
int set_test(i) int i; { if (i == 12 || i == 15 || i == 17) return 0; return 1; }
int i_mul(a, b) int a, b; { return a * b; }
int i_div(a, b) int a, b; { return a / b; }
int i_mod(a, b) int a, b; { return a % b; }
