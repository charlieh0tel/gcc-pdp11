/* Callee side of the ABI test. */

#include "abi.h"

extern int qsort();
extern int sprintf();
extern int strcmp();

int lib_args(c, s, l, u, p)
char c;
int s;
long l;
unsigned u;
char *p;
{
	int bad;

	bad = 0;
	if (c != 'x')
		bad |= 1;
	if (s != -1234)
		bad |= 2;
	if (l != 0x12345678L)
		bad |= 4;
	if (u != 0xfedc)
		bad |= 8;
	if (p[0] != 'o' || p[1] != 'k' || p[2] != 0)
		bad |= 16;
	return bad;
}

long lib_lret(a)
int a;
{
	return 0x12345678L + a;
}

unsigned long lib_ulret()
{
	return 0xfedcba98L;
}

char lib_cret()
{
	return -5;
}

char *lib_pret()
{
	return "abc";
}

/* Use every register variable the compiler will give us. */
int lib_regs(x)
int x;
{
	register int a, b, c;

	a = x + 100;
	b = a * 3;
	c = b - x;
	a = a + b + c;
	return a;
}

int lib_call(fn, x)
int (*fn)();
int x;
{
	return (*fn)(x) + 1;
}

long lib_lcall(fn, x)
long (*fn)();
long x;
{
	return (*fn)(x) + 1;
}

double lib_dcall(fn, x)
double (*fn)();
double x;
{
	return (*fn)(x) + 1.0;
}

static int lib_cmp(a, b)
int *a, *b;
{
	return *a - *b;
}

int lib_sort(v, n)
int *v;
int n;
{
	qsort((char *)v, n, sizeof(int), lib_cmp);
	return v[0];
}

long lib_lmul(a, b)
long a, b;
{
	return a * b;
}

long lib_ldiv(a, b)
long a, b;
{
	return a / b;
}

long lib_lmod(a, b)
long a, b;
{
	return a % b;
}

long lib_lshl(a, n)
long a;
int n;
{
	return a << n;
}

long lib_lshr(a, n)
long a;
int n;
{
	return a >> n;
}

unsigned long lib_uldiv(a, b)
unsigned long a, b;
{
	return a / b;
}

double lib_dadd(a, b)
double a, b;
{
	return a + b;
}

float lib_fhalf(x)
float x;
{
	return x / 2;
}

int lib_dargs(i, d, l, f, j)
int i;
double d;
long l;
float f;
int j;
{
	int bad;

	bad = 0;
	if (i != 7)
		bad |= 1;
	if (d != 2.5)
		bad |= 2;
	if (l != 100000L)
		bad |= 4;
	if (f != 0.25)
		bad |= 8;
	if (j != -7)
		bad |= 16;
	return bad;
}

/* Use several floating-point registers at once. */
double lib_dregs(x)
double x;
{
	double a, b, c;

	a = x + 1.0;
	b = a * 2.0;
	c = b - x;
	return (a * b) + (c / 2.0);
}

long lib_dtol(d)
double d;
{
	return (long)d;
}

int lib_dtoi(d)
double d;
{
	return (int)d;
}

double lib_ltod(l)
long l;
{
	return (double)l;
}

int lib_ifmt(buf)
char *buf;
{
	sprintf(buf, "%d %ld %s %c %x", -12, 1234567L, "str", 'q', 0xbeef);
	return strcmp(buf, "-12 1234567 str q beef");
}

int lib_dfmt(buf)
char *buf;
{
	double d;

	d = 2.5;
	sprintf(buf, "%.3f", d);
	return strcmp(buf, "2.500");
}

struct pair lib_pair(a, b)
int a, b;
{
	struct pair p;

	p.a = a;
	p.b = b;
	return p;
}

struct big lib_big(seed)
int seed;
{
	struct big r;
	int i;

	for (i = 0; i < 6; i++)
		r.v[i] = seed + i;
	r.l = 0x12345678L;
	return r;
}

int lib_parg(x, p, y)
int x;
struct pair p;
int y;
{
	int bad;

	bad = 0;
	if (x != 1)
		bad |= 1;
	if (p.a != 2 || p.b != 3)
		bad |= 2;
	if (y != 4)
		bad |= 4;
	return bad;
}

int lib_barg(b)
struct big b;
{
	int bad, i;

	bad = 0;
	for (i = 0; i < 6; i++)
		if (b.v[i] != 10 + i)
			bad |= 1;
	if (b.l != 0x12345678L)
		bad |= 2;
	return bad;
}
