/* Caller side of the ABI test. Riskier tests come later, so that a crash
   leaves the earlier results on the terminal. */

#include <stdio.h>
#include "abi.h"

extern double atof();
extern long atol();
extern int qsort();
extern int strcmp();
extern char *malloc();

static int failed;

static check(name, ok)
char *name;
int ok;
{
	if (ok) {
		printf("ok %s\n", name);
	} else {
		failed++;
		printf("FAIL %s\n", name);
	}
}

int main_cb(x)
int x;
{
	return x * 2;
}

long main_lcb(x)
long x;
{
	return x * 2;
}

double main_dcb(x)
double x;
{
	return x * 2.0;
}

static int main_cmp(a, b)
int *a, *b;
{
	return *b - *a;
}

static test_ints()
{
	char *p;

	check("args", lib_args('x', -1234, 0x12345678L, 0xfedc, "ok") == 0);
	check("lret", lib_lret(1) == 0x12345679L);
	check("ulret", lib_ulret() == 0xfedcba98L);
	check("cret", lib_cret() == -5);
	p = lib_pret();
	check("pret", p[0] == 'a' && p[1] == 'b' && p[2] == 'c' && p[3] == 0);
}

static test_regs()
{
	register int a, b, c;
	long l;

	a = 11;
	b = 22;
	c = 33;
	l = 0x01020304L;
	check("regs-value", lib_regs(1) == 706);
	check("regs-saved", a == 11 && b == 22 && c == 33);
	check("long-local", l == 0x01020304L);
}

static test_callbacks()
{
	int v[5];
	int i;

	check("call", lib_call(main_cb, 21) == 43);
	check("lcall", lib_lcall(main_lcb, 100000L) == 200001L);
	check("dcall", lib_dcall(main_dcb, 1.5) == 4.0);
	v[0] = 3;
	v[1] = 1;
	v[2] = 5;
	v[3] = 2;
	v[4] = 4;
	check("sort-lib", lib_sort(v, 5) == 1 && v[4] == 5);
	qsort((char *)v, 5, sizeof(int), main_cmp);
	for (i = 0; i < 5; i++)
		if (v[i] != 5 - i)
			break;
	check("sort-main", i == 5);
}

static test_long_math()
{
	check("lmul", lib_lmul(1000L, 70000L) == 70000000L);
	check("lmul-neg", lib_lmul(-1000L, 70000L) == -70000000L);
	check("ldiv", lib_ldiv(70000000L, 1000L) == 70000L);
	check("ldiv-neg", lib_ldiv(-70000000L, 1000L) == -70000L);
	check("lmod", lib_lmod(70000123L, 1000L) == 123L);
	check("lshl", lib_lshl(0x00012345L, 8) == 0x01234500L);
	check("lshr", lib_lshr(0x01234500L, 8) == 0x00012345L);
	check("uldiv", lib_uldiv(0xfffffffeL, 2L) == 0x7fffffffL);
}

static test_double()
{
	double a;

	check("dadd", lib_dadd(1.5, 2.5) == 4.0);
	check("fhalf", lib_fhalf(3.0) == 1.5);
	check("dargs", lib_dargs(7, 2.5, 100000L, 0.25, -7) == 0);
	a = 3.5;
	check("dregs-value", lib_dregs(1.0) == 9.5);
	check("dregs-saved", a == 3.5);
	check("expr-over-call", lib_dadd(1.0, 2.0) * lib_dadd(3.0, 4.0) == 21.0);
	check("dtol", lib_dtol(100000.0) == 100000L);
	check("dtoi", lib_dtoi(-300.0) == -300);
	check("ltod", lib_ltod(100000L) == 100000.0);
}

static test_libc()
{
	char buf[64];
	char *m;

	check("atol", atol("1234567") == 1234567L);
	check("atof", atof("2.5") == 2.5);
	m = malloc(100);
	check("malloc", m != 0);
	check("ifmt-lib", lib_ifmt(buf) == 0);
	sprintf(buf, "%d %ld %s %c %x", -12, 1234567L, "str", 'q', 0xbeef);
	check("ifmt-main", strcmp(buf, "-12 1234567 str q beef") == 0);
}

static test_float_format()
{
	char buf[64];
	double d;

	d = 2.5;
	sprintf(buf, "%.3f", d);
	printf("main %%.3f gave [%s]\n", buf);
	check("dfmt-main", strcmp(buf, "2.500") == 0);
	check("dfmt-lib", lib_dfmt(buf) == 0);
	printf("lib %%.3f gave [%s]\n", buf);
}

static test_structs()
{
	struct pair p;
	struct pair q;
	struct big b;
	int i;

	/* Arguments first: a broken struct return can crash the program. */
	q.a = 2;
	q.b = 3;
	check("pair-arg", lib_parg(1, q, 4) == 0);
	for (i = 0; i < 6; i++)
		b.v[i] = 10 + i;
	b.l = 0x12345678L;
	check("big-arg", lib_barg(b) == 0);
	p = lib_pair(3, 4);
	check("pair-ret", p.a == 3 && p.b == 4);
	/* A new seed, so that a return that stores nothing cannot pass by leaving
	   the values from the argument test in place. */
	b = lib_big(20);
	for (i = 0; i < 6; i++)
		if (b.v[i] != 20 + i)
			break;
	check("big-ret", i == 6 && b.l == 0x12345678L);
}

main()
{
	setbuf(stdout, (char *)0);
	test_ints();
	test_regs();
	test_callbacks();
	test_long_math();
	test_double();
	test_libc();
	test_float_format();
	test_structs();
	if (failed == 0)
		printf("abi: ok\n");
	else
		printf("abi: %d failed\n", failed);
	exit(failed != 0);
}
