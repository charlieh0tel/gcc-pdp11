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
unsigned bs16(a) unsigned a; { return __builtin_bswap16(a); }
unsigned long bs32(a) unsigned long a; { return __builtin_bswap32(a); }
unsigned long long bs64(a) unsigned long long a; { return __builtin_bswap64(a); }
/* Single bit tests of multiword values, as values and as branches. */
int nb0(x) long x; { return !(x & 1L); }
int nb1(x) long x; { return !(x & 2L); }
int nb15(x) long x; { return !(x & 0x8000L); }
int nb16(x) long x; { return !(x & 0x10000L); }
int nb17(x) long x; { return !(x & 0x20000L); }
int nb31(x) long x; { return !(x & 0x80000000L); }
int tb1(x) long x; { if (x & 2L) return 1; return 0; }
int tb17(x) long x; { if (x & 0x20000L) return 1; return 0; }
int vb1(x) long x; { _Bool b = (x & 2L) != 0; return b; }
int vb17(x) long x; { _Bool b = (x & 0x20000L) != 0; return b; }
int llb1(x) long long x; { return !(x & 2LL); }
int llb33(x) long long x; { return !(x & 0x200000000LL); }
/* Rotates, which compilers recognize from this idiom. */
unsigned rl1(a) unsigned a; { return (a << 1) | (a >> 15); }
unsigned rl4(a) unsigned a; { return (a << 4) | (a >> 12); }
unsigned rr1(a) unsigned a; { return (a >> 1) | (a << 15); }
unsigned rr4(a) unsigned a; { return (a >> 4) | (a << 12); }
unsigned rlv(a, n) unsigned a; int n; { return (a << (n & 15)) | (a >> (-n & 15)); }
unsigned rrv(a, n) unsigned a; int n; { return (a >> (n & 15)) | (a << (-n & 15)); }
int i_mul(a, b) int a, b; { return a * b; }
int i_div(a, b) int a, b; { return a / b; }
int i_mod(a, b) int a, b; { return a % b; }

double round_float(d) double d; { return (float)d; }
void *return_address() { return __builtin_return_address(0); }

/* Native modf and atof overwrite fr1 and up, so a double kept in a register has to
   survive those calls. */
extern double modf();
extern double atof();
double held_across_modf(x) double x; {
	double whole;
	double fraction;
	double tripled;

	tripled = x * 3.0;
	fraction = modf(x, &whole);
	return tripled + fraction + whole;
}
double held_across_atof(x) double x; {
	double doubled;

	doubled = x * 2.0;
	return doubled + atof("0.5");
}

/* A long long sum of two memory operands into a register, with a frame pointer,
   leaves too few registers for reload unless the insn is split first. At -O1
   and -Os this was an internal compiler error. */
struct ll_value { int flag; long long i; };
static int ll_ops[] = { 0, 1, 2, 0, 3, 3, 3 };
static int ll_next;
static struct ll_value ll_values[8];

__attribute__((optimize("no-omit-frame-pointer")))
static struct ll_value *ll_evaluate(depth) int depth; {
	struct ll_value *left = &ll_values[ll_next];
	struct ll_value *right = &ll_values[ll_next + 1];
	long long result = 0;
	int op;

	for (op = ll_ops[ll_next++]; op < 3 && depth; op = ll_ops[ll_next++]) {
		switch (op) {
		case 0:
			result = left->i + right->i;
			/* fall through */
		case 1: {
			int nonzero = left->i != 0;

			right = ll_evaluate(depth - 1);
			left = nonzero ? left : right;
		}
		}
		if (op != 2)
			left->i = result;
	}
	return left;
}

/* Returns values[0] + values[1], 0x300000001. */
long long ll_expression() {
	int n;

	for (n = 0; n < 8; n++)
		ll_values[n].i = 0x100000000LL * (n + 1) + n;
	ll_next = 0;
	return ll_evaluate(2)->i;
}
