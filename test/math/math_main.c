/* Check multiword comparison and arithmetic in GCC output. Prints the same
   final line as the ABI test so that build.sh can run both the same way. */

#include <stdio.h>
#include "bitfield.h"

extern int s_lt(), s_le(), s_gt(), s_ge(), s_eq();
extern int u_lt(), u_le(), u_gt(), u_ge();
extern int sl_lt(), sl_ge(), sl_gt(), sl_le();
extern int ul_lt(), ul_ge(), ul_gt(), ul_le();
extern int br_lt(), br_ge(), zero_lt(), zero_gt(), zero_le(), zero_ge();
extern long l_mul(), l_div(), l_mod(), wide_mul(), const_mul();
extern unsigned long ul_mul(), ul_div(), ul_mod();
extern long long ll_mul(), ll_div(), ll_mod();
extern long l_shl(), l_sar();
extern unsigned long ul_shr();
extern int i_mul(), i_div(), i_mod();
extern unsigned u_shr();
extern int i_sar(), i_shl(), c_sar(), set_test();
extern long l_load();
extern long long ll_load();
extern unsigned char c_shr();
extern int nb0(), nb1(), nb15(), nb16(), nb17(), nb31();
extern int tb1(), tb17(), vb1(), vb17(), llb1(), llb33();
extern unsigned rl1(), rl4(), rr1(), rr4(), rlv(), rrv(), bs16();
extern unsigned long bs32();
extern unsigned long long bs64();
extern double round_float();
extern void *return_address();
extern double held_across_modf();
extern double held_across_atof();
extern long long ll_expression();

/* Values in ascending order, chosen around word boundaries. */
static long slong_v[] = {
	(-0x7fffffffL - 1), -0x10000L, -0x8001L, -0x8000L, -1L, 0L, 1L,
	0x7fffL, 0x8000L, 0xffffL, 0x10000L, 0x10001L, 0x18000L, 0x7fffffffL
};
#define SLONG_N (sizeof(slong_v) / sizeof(slong_v[0]))

static unsigned long ulong_v[] = {
	0UL, 1UL, 0x7fffUL, 0x8000UL, 0xffffUL, 0x10000UL, 0x18000UL,
	0x7fffffffUL, 0x80000000UL, 0xffff0000UL, 0xffff8000UL, 0xffffffffUL
};
#define ULONG_N (sizeof(ulong_v) / sizeof(ulong_v[0]))

static long long sll_v[] = {
	(-0x7fffffffffffffffLL - 1), -0x100000000LL, -0x80000000LL, -0x8000LL,
	-1LL, 0LL, 1LL, 0x8000LL, 0x10000LL, 0x80000000LL, 0x100000000LL,
	0x800000000000LL, 0x7fffffffffffffffLL
};
#define SLL_N (sizeof(sll_v) / sizeof(sll_v[0]))

static unsigned long long ull_v[] = {
	0ULL, 1ULL, 0x8000ULL, 0x10000ULL, 0x80000000ULL, 0x100000000ULL,
	0x800000000000ULL, 0x7fffffffffffffffULL, 0x8000000000000000ULL,
	0xffffffff00000000ULL, 0xffffffffffff8000ULL, 0xffffffffffffffffULL
};
#define ULL_N (sizeof(ull_v) / sizeof(ull_v[0]))

/* Each row: a * b == c, and all three fit in a long. */
static struct mulrow {
	long a, b, c;
} mul_v[] = {
	{ 3L, 5L, 15L },
	{ -3L, 5L, -15L },
	{ 1000L, 70000L, 70000000L },
	{ -1000L, 70000L, -70000000L },
	{ 65536L, 2L, 131072L },
	{ 300L, 300L, 90000L },
	{ 32767L, 32767L, 1073676289L },
	{ 46340L, 46341L, 2147441940L },
	{ -46340L, 46341L, -2147441940L }
};
#define MUL_N (sizeof(mul_v) / sizeof(mul_v[0]))

static int failed;

static void bad(name, i, j)
char *name;
int i, j;
{
	failed++;
	printf("FAIL %s %d %d\n", name, i, j);
}

static void test_slong()
{
	int i, j;

	for (i = 0; i < SLONG_N; i++)
		for (j = 0; j < SLONG_N; j++) {
			long a = slong_v[i], b = slong_v[j];

			if (s_lt(a, b) != (i < j)) bad("s_lt", i, j);
			if (s_le(a, b) != (i <= j)) bad("s_le", i, j);
			if (s_gt(a, b) != (i > j)) bad("s_gt", i, j);
			if (s_ge(a, b) != (i >= j)) bad("s_ge", i, j);
			if (s_eq(a, b) != (i == j)) bad("s_eq", i, j);
			if (br_lt(a, b) != (i < j)) bad("br_lt", i, j);
			if (br_ge(a, b) != (i >= j)) bad("br_ge", i, j);
		}
	for (i = 0; i < SLONG_N; i++) {
		long a = slong_v[i];
		/* Index 5 of the table is zero. */
		if (zero_lt(a) != (i < 5)) bad("zero_lt", i, 0);
		if (zero_le(a) != (i <= 5)) bad("zero_le", i, 0);
		if (zero_gt(a) != (i > 5)) bad("zero_gt", i, 0);
		if (zero_ge(a) != (i >= 5)) bad("zero_ge", i, 0);
	}
	printf("signed long compare done\n");
}

static void test_ulong()
{
	int i, j;

	for (i = 0; i < ULONG_N; i++)
		for (j = 0; j < ULONG_N; j++) {
			unsigned long a = ulong_v[i], b = ulong_v[j];

			if (u_lt(a, b) != (i < j)) bad("u_lt", i, j);
			if (u_le(a, b) != (i <= j)) bad("u_le", i, j);
			if (u_gt(a, b) != (i > j)) bad("u_gt", i, j);
			if (u_ge(a, b) != (i >= j)) bad("u_ge", i, j);
		}
	printf("unsigned long compare done\n");
}

static void test_longlong()
{
	int i, j;

	for (i = 0; i < SLL_N; i++)
		for (j = 0; j < SLL_N; j++) {
			if (sl_lt(sll_v[i], sll_v[j]) != (i < j)) bad("sl_lt", i, j);
			if (sl_ge(sll_v[i], sll_v[j]) != (i >= j)) bad("sl_ge", i, j);
			if (sl_gt(sll_v[i], sll_v[j]) != (i > j)) bad("sl_gt", i, j);
			if (sl_le(sll_v[i], sll_v[j]) != (i <= j)) bad("sl_le", i, j);
		}
	for (i = 0; i < ULL_N; i++)
		for (j = 0; j < ULL_N; j++) {
			if (ul_lt(ull_v[i], ull_v[j]) != (i < j)) bad("ul_lt", i, j);
			if (ul_ge(ull_v[i], ull_v[j]) != (i >= j)) bad("ul_ge", i, j);
			if (ul_gt(ull_v[i], ull_v[j]) != (i > j)) bad("ul_gt", i, j);
			if (ul_le(ull_v[i], ull_v[j]) != (i <= j)) bad("ul_le", i, j);
		}
	printf("long long compare done\n");
}

static void test_long_math()
{
	int i;

	for (i = 0; i < MUL_N; i++) {
		long a = mul_v[i].a, b = mul_v[i].b, c = mul_v[i].c;
		/* The remainder takes the sign of the dividend. */
		long r = c < 0 ? -1L : 1L;

		if (l_mul(a, b) != c) bad("l_mul", i, 0);
		if (l_mul(b, a) != c) bad("l_mul-swap", i, 0);
		if (l_div(c, b) != a) bad("l_div", i, 0);
		if (l_mod(c, b) != 0L) bad("l_mod-zero", i, 0);
		if (l_div(c + r, b) != a) bad("l_div-r", i, 0);
		if (l_mod(c + r, b) != r) bad("l_mod-r", i, 0);
	}
	if (wide_mul(300, 300) != 90000L) bad("wide", 0, 0);
	if (wide_mul(-300, 300) != -90000L) bad("wide", 1, 0);
	if (wide_mul(32767, 32767) != 1073676289L) bad("wide", 2, 0);
	/* 32768 alone would be a long, so spell the smallest int this way. */
	if (wide_mul(-32767 - 1, -32767 - 1) != 1073741824L) bad("wide", 3, 0);
	if (const_mul(70000L) != 70000000L) bad("const_mul", 0, 0);
	if (ul_mul(0x10000UL, 0xffffUL) != 0xffff0000UL) bad("ul_mul", 0, 0);
	if (ul_div(0xfffffffeUL, 2UL) != 0x7fffffffUL) bad("ul_div", 0, 0);
	if (ul_div(0xffffffffUL, 0x10000UL) != 0xffffUL) bad("ul_div", 1, 0);
	if (ul_mod(0xffffffffUL, 0x10000UL) != 0xffffUL) bad("ul_mod", 0, 0);
	if (ul_div(0x80000000UL, 0x8000UL) != 0x10000UL) bad("ul_div", 2, 0);
	if (l_shl(0x12345L, 8) != 0x1234500L) bad("l_shl", 0, 0);
	if (l_sar(-0x10000L, 8) != -0x100L) bad("l_sar", 0, 0);
	if (ul_shr(0xffff0000UL, 16) != 0xffffUL) bad("ul_shr", 0, 0);
	if (i_mul(12, 11) != 132) bad("i_mul", 0, 0);
	if (i_div(-100, 7) != -14) bad("i_div", 0, 0);
	if (i_mod(-100, 7) != -2) bad("i_mod", 0, 0);
	printf("long math done\n");
}

/* Static initializers fix the layout, so run-time reads must agree with them,
   and a run-time write must leave the same bytes that an initializer would. */
static void test_bitfields()
{
	static struct s32 s = { 5, 0x4abcdL };
	static struct s32 sn = { 5, -3L };
	static struct u32 u = { 5, 0xabcdefUL, 9 };
	static struct w20 w = { 0xabcdeUL, 0x123 };
	static struct l52 l = { 0x123, 0xFFF000FFF000FLL };
	static struct l40 m = { 7, 0x123456789aULL, 0xbeef };
	struct s32 s2 = { 5, 0 };
	struct u32 u2 = { 5, 0, 9 };
	struct w20 w2 = { 0, 0x123 };
	struct l52 l2 = { 0x123, 0 };
	struct l40 m2 = { 7, 0, 0xbeef };

	if (get_s32b(&s) != 0x4abcdL) bad("s32-read", 0, 0);
	if (get_s32b(&sn) != -3L) bad("s32-read", 1, 0);
	if (get_u32b(&u) != 0xabcdefUL) bad("u32-read", 0, 0);
	if (get_w20a(&w) != 0xabcdeUL) bad("w20-read", 0, 0);
	if (get_l52b(&l) != (long long)0xFFFFFF000FFF000FULL) bad("l52-read", 0, 0);
	if (get_l40b(&m) != 0x123456789aULL) bad("l40-read", 0, 0);
	set_s32b(&s2, 0x4abcdL);
	if (memcmp(&s, &s2, sizeof s) != 0) bad("s32-write", 0, 0);
	set_u32b(&u2, 0xabcdefUL);
	if (memcmp(&u, &u2, sizeof u) != 0) bad("u32-write", 0, 0);
	set_w20a(&w2, 0xabcdeUL);
	if (memcmp(&w, &w2, sizeof w) != 0) bad("w20-write", 0, 0);
	set_l52b(&l2, 0xFFF000FFF000FLL);
	if (memcmp(&l, &l2, sizeof l) != 0) bad("l52-write", 0, 0);
	set_l40b(&m2, 0x123456789aULL);
	if (memcmp(&m, &m2, sizeof m) != 0) bad("l40-write", 0, 0);
	printf("bit-fields done\n");
}

/* Unaligned whole values must keep value layout, so run-time access must agree
   with static initializers and with a copy made byte by byte. */
static void test_packed()
{
	static struct pl pl = { 1, 0x12345678L };
	static struct pll pll = { 1, 0x0123456789abcdefLL };
	static long aligned_l = 0x12345678L;
	static long long aligned_ll = 0x0123456789abcdefLL;
	struct pl pl2 = { 1, 0 };
	struct pll pll2 = { 1, 0 };
	struct p32 p322 = { 0x1234, 0 };

	if (get_pl(&pl) != 0x12345678L) bad("pl-read", 0, 0);
	if (memcmp(&pl.v, &aligned_l, sizeof aligned_l) != 0) bad("pl-layout", 0, 0);
	set_pl(&pl2, 0x12345678L);
	if (memcmp(&pl, &pl2, sizeof pl) != 0) bad("pl-write", 0, 0);
	if (get_pll(&pll) != 0x0123456789abcdefLL) bad("pll-read", 0, 0);
	if (memcmp(&pll.v, &aligned_ll, sizeof aligned_ll) != 0) bad("pll-layout", 0, 0);
	set_pll(&pll2, 0x0123456789abcdefLL);
	if (memcmp(&pll, &pll2, sizeof pll) != 0) bad("pll-write", 0, 0);
	/* A bit-field of exactly 32 bits has value layout at run time, but a static
	   initializer writes it low bits first, so only check a round trip. */
	set_p32(&p322, 0x56789abcUL);
	if (get_p32(&p322) != 0x56789abcUL || p322.half != 0x1234) bad("p32", 0, 0);
	printf("packed values done\n");
}

/* Each single bit test sees only its own bit, in either word. */
static void test_bits()
{
	if (nb0(1L) != 0 || nb0(0x10000L) != 1) bad("nb0", 0, 0);
	if (nb1(2L) != 0 || nb1(0x20000L) != 1) bad("nb1", 0, 0);
	if (nb15(0x8000L) != 0 || nb15(0x80000000L) != 1) bad("nb15", 0, 0);
	if (nb16(0x10000L) != 0 || nb16(1L) != 1) bad("nb16", 0, 0);
	if (nb17(0x20000L) != 0 || nb17(2L) != 1) bad("nb17", 0, 0);
	if (nb31(0x80000000L) != 0 || nb31(0x8000L) != 1) bad("nb31", 0, 0);
	if (tb1(2L) != 1 || tb1(0x20000L) != 0) bad("tb1", 0, 0);
	if (tb17(0x20000L) != 1 || tb17(2L) != 0) bad("tb17", 0, 0);
	if (vb1(2L) != 1 || vb1(0x20000L) != 0) bad("vb1", 0, 0);
	if (vb17(0x20000L) != 1 || vb17(2L) != 0) bad("vb17", 0, 0);
	if (llb1(2LL) != 0 || llb1(0x200000000LL) != 1) bad("llb1", 0, 0);
	if (llb33(0x200000000LL) != 0 || llb33(2LL) != 1) bad("llb33", 0, 0);
	printf("bit tests done\n");
}

static void test_rotates()
{
	int n;

	if (rl1(0x8001U) != 0x0003U) bad("rl1", 0, 0);
	if (rl4(0xf001U) != 0x001fU) bad("rl4", 0, 0);
	if (rr1(0x8001U) != 0xc000U) bad("rr1", 0, 0);
	if (rr4(0x100fU) != 0xf100U) bad("rr4", 0, 0);
	for (n = 0; n < 16; n++) {
		unsigned want_left = (0x8421U << n) | (n ? 0x8421U >> (16 - n) : 0U);
		unsigned want_right = (0x8421U >> n) | (n ? 0x8421U << (16 - n) : 0U);

		if (rlv(0x8421U, n) != want_left) bad("rlv", n, 0);
		if (rrv(0x8421U, n) != want_right) bad("rrv", n, 0);
	}
	printf("rotates done\n");
	if (bs16(0x1234U) != 0x3412U) bad("bs16", 0, 0);
	if (bs32(0x12345678UL) != 0x78563412UL) bad("bs32", 0, 0);
	if (bs64(0x0123456789abcdefULL) != 0xefcdab8967452301ULL) bad("bs64", 0, 0);
	printf("byte swaps done\n");
}

/* Variable and constant-sized shifts, including a count of zero. */
static void test_shifts()
{
	static long loaded = 0x12345678L;
	static long *loaded_p = &loaded;
	static long long loaded_ll = 0x0123456789abcdefLL;
	static long long *loaded_ll_p = &loaded_ll;
	int i;

	if (u_shr(0xffffU, 0) != 0xffffU) bad("u_shr", 0, 0);
	if (u_shr(0x8001U, 0) != 0x8001U) bad("u_shr", 1, 0);
	if (u_shr(0x8001U, 1) != 0x4000U) bad("u_shr", 2, 0);
	if (u_shr(0x8000U, 15) != 1U) bad("u_shr", 3, 0);
	if (u_shr(0xffffU, 4) != 0x0fffU) bad("u_shr", 4, 0);
	if (i_sar(-1, 0) != -1) bad("i_sar", 0, 0);
	if (i_sar(-0x4000, 4) != -0x400) bad("i_sar", 1, 0);
	if (i_sar(0x4000, 14) != 1) bad("i_sar", 2, 0);
	if (i_shl(1, 0) != 1) bad("i_shl", 0, 0);
	if (i_shl(1, 14) != 0x4000) bad("i_shl", 1, 0);
	if (ul_shr(0xffffffffUL, 0) != 0xffffffffUL) bad("ul_shr", 1, 0);
	if (ul_shr(0x80000001UL, 0) != 0x80000001UL) bad("ul_shr", 2, 0);
	if (ul_shr(0x80000000UL, 31) != 1UL) bad("ul_shr", 3, 0);
	if (ul_shr(0xffff0000UL, 20) != 0xfffUL) bad("ul_shr", 4, 0);
	if (l_sar(-1L, 0) != -1L) bad("l_sar", 1, 0);
	if (l_sar(-0x40000000L, 20) != -0x400L) bad("l_sar", 2, 0);
	if (l_shl(1L, 0) != 1L) bad("l_shl", 1, 0);
	if (l_shl(1L, 30) != 0x40000000L) bad("l_shl", 2, 0);
	if (c_shr(0x80, 0) != 0x80) bad("c_shr", 0, 0);
	if (c_shr(0x80, 7) != 1) bad("c_shr", 1, 0);
	if (c_sar(-128, 0) != -128) bad("c_sar", 0, 0);
	if (c_sar(-128, 3) != -16) bad("c_sar", 1, 0);
	for (i = 10; i < 20; i++)
		if (set_test(i) != !(i == 12 || i == 15 || i == 17))
			bad("set_test", i, 0);
	if (l_load(&loaded_p) != 0x12345678L) bad("l_load", 0, 0);
	if (ll_load(&loaded_ll_p) != 0x0123456789abcdefLL) bad("ll_load", 0, 0);
	printf("shifts and loads done\n");
}

static void test_longlong_math()
{
	if (ll_mul(0x100000000LL, 3LL) != 0x300000000LL) bad("ll_mul", 0, 0);
	if (ll_mul(1000000LL, 1000000LL) != 1000000000000LL) bad("ll_mul", 1, 0);
	if (ll_mul(-1000000LL, 1000000LL) != -1000000000000LL) bad("ll_mul", 2, 0);
	if (ll_div(1000000000000LL, 1000000LL) != 1000000LL) bad("ll_div", 0, 0);
	if (ll_div(-1000000000000LL, 1000000LL) != -1000000LL) bad("ll_div", 1, 0);
	if (ll_mod(1000000000123LL, 1000LL) != 123LL) bad("ll_mod", 0, 0);
	if (ll_expression() != 0x300000001LL) bad("ll_expression", 0, 0);
	printf("long long math done\n");
}

/* 1 + 2^-30 is 1 in float, and a register holds it as double unless rounded. */
static void test_float_round()
{
	double d;

	d = 1.0 + 1.0 / 1073741824.0;
	if (round_float(d) != 1.0) bad("round_float", 0, 0);
	if (round_float(1.5) != 1.5) bad("round_float", 1, 0);
	printf("float round done\n");
}

static void test_float_across_call()
{
	if (held_across_modf(2.5) != 10.0) bad("held_across_modf", 0, 0);
	if (held_across_atof(1.5) != 3.5) bad("held_across_atof", 0, 0);
	printf("float across call done\n");
}

static void test_return_address()
{
	extern char etext[];
	void *first, *second;

	/* Two call sites give two different addresses in the text segment. */
	first = return_address();
	second = return_address();
	if (first == second) bad("return_address", 0, 0);
	if (first == 0 || (char *)first >= etext) bad("return_address", 1, 0);
	if (second == 0 || (char *)second >= etext) bad("return_address", 2, 0);
	printf("return address done\n");
}

int main()
{
	setbuf(stdout, (char *)0);
	test_slong();
	test_ulong();
	test_longlong();
	test_long_math();
	test_shifts();
	test_bits();
	test_rotates();
	test_bitfields();
	test_packed();
	test_longlong_math();
	test_float_round();
	test_float_across_call();
	test_return_address();
	if (failed == 0)
		printf("abi: ok\n");
	else
		printf("math: %d failed\n", failed);
	exit(failed != 0);
}
