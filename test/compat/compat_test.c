/* Checks the compat headers and library on a real 2.11BSD system. Each check prints
   only on failure, and an atexit handler prints the final line, so that line also
   shows that atexit and stdio cleanup work. */

#include <arpa/inet.h>
#include <assert.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <fcntl.h>
#include <grp.h>
#include <inttypes.h>
#include <libgen.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <ndbm.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pwd.h>
#include <setjmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/socket.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

/* The bounds tests truncate on purpose. */
#pragma GCC diagnostic ignored "-Wformat-truncation"

static_assert(sizeof(int) == 2, "int");
static_assert(sizeof(long) == 4, "long");
static_assert(sizeof(long long) == 8, "long long");
static_assert(sizeof(size_t) == 2, "size_t");
static_assert(sizeof(uint32_t) == 4, "uint32_t");
static_assert(sizeof(uint64_t) == 8, "uint64_t");
static_assert(USHRT_MAX == 65535U, "USHRT_MAX type");
static_assert(INT_MAX == 32767, "INT_MAX");
static_assert(TIOCGETP == 0x40067408L, "TIOCGETP uses group t");
static_assert(TIOCSETN == 0x8006740aL, "TIOCSETN uses group t");
static_assert(LTOSTOP == 0x0040, "native LTOSTOP after termios.h");
static_assert(LNOFLSH == (int)0x8000, "native LNOFLSH after termios.h");

static int failures;

/* Functions the compat headers rename to declare again, with their types. */
static void (*const zero_bytes)(void *, size_t) = bzero;
static int (*const close_directory)(DIR *) = closedir;
static struct netent *(*const network_by_address)(long, int) = getnetbyaddr;
static struct netent *(*const network_by_name)(const char *) = getnetbyname;
static struct netent *(*const network_entry)(void) = getnetent;
static struct protoent *(*const protocol_by_number)(int) = getprotobynumber;
static struct protoent *(*const protocol_entry)(void) = getprotoent;
static struct servent *(*const service_entry)(void) = getservent;
static int (*const set_password_open)(int) = setpassent;
static void (*const set_password_file)(const char *) = setpwfile;
static long (*const database_order)(DBM *, datum) = dbm_forder;

static void fail(const char *name, const char *detail) {
  printf("FAIL %s: %s\n", name, detail);
  failures++;
}

static void check(const char *name, int condition) {
  if (!condition) fail(name, "false");
}

static void check_format(const char *expected, int count, const char *actual) {
  if (strcmp(expected, actual) != 0) fail(expected, actual);
  if (count != (int)strlen(expected)) fail(expected, "count");
}

#define FORMAT(expected, ...)                             \
  do {                                                    \
    char text[128];                                       \
    int count = snprintf(text, sizeof text, __VA_ARGS__); \
    check_format(expected, count, text);                  \
  } while (0)

static void test_integers(void) {
  FORMAT("42", "%d", 42);
  FORMAT("-42", "%d", -42);
  FORMAT("-32768", "%d", INT_MIN);
  FORMAT("65535", "%u", 65535U);
  FORMAT("177777", "%o", 65535U);
  FORMAT("ffff", "%x", 65535U);
  FORMAT("FFFF", "%X", 65535U);
  FORMAT("0xff", "%#x", 255);
  FORMAT("0377", "%#o", 255);
  FORMAT("0", "%x", 0);
  FORMAT("0", "%#x", 0);
  FORMAT("", "%.0d", 0);
  FORMAT("   42", "%5d", 42);
  FORMAT("42   |", "%-5d|", 42);
  FORMAT("00042", "%05d", 42);
  FORMAT("-0042", "%05d", -42);
  FORMAT("+42", "%+d", 42);
  FORMAT(" 42", "% d", 42);
  FORMAT("  007", "%5.3d", 7);
  FORMAT("   42", "%*d", 5, 42);
  FORMAT("42   |", "%*d|", -5, 42);
  FORMAT("007", "%.*d", 3, 7);
  FORMAT("-1", "%hd", -1);
  FORMAT("-1", "%hhd", 255);
  FORMAT("255", "%hhu", 255);
  FORMAT("2147483647", "%ld", 2147483647L);
  FORMAT("-2147483648", "%ld", LONG_MIN);
  FORMAT("4294967295", "%lu", ULONG_MAX);
  FORMAT("ffffffff", "%lx", ULONG_MAX);
  FORMAT("9223372036854775807", "%lld", LLONG_MAX);
  FORMAT("-9223372036854775808", "%lld", LLONG_MIN);
  FORMAT("18446744073709551615", "%llu", ULLONG_MAX);
  FORMAT("ffffffffffffffff", "%llx", ULLONG_MAX);
  FORMAT("1777777777777777777777", "%llo", ULLONG_MAX);
  FORMAT("1000000000000", "%" PRId64, (int64_t)1000000000000LL);
  FORMAT("70000", "%" PRIu32, (uint32_t)70000);
  FORMAT("12", "%zu", sizeof(int[6]));
  FORMAT("-3", "%td", (ptrdiff_t)-3);
  FORMAT("5", "%jd", (intmax_t)5);
  FORMAT("1 2 3 4", "%d %ld %lld %d", 1, 2L, 3LL, 4);
}

static void test_others(void) {
  int position = 0;
  FORMAT("a", "%c", 'a');
  FORMAT("  a", "%3c", 'a');
  FORMAT("%", "%%");
  FORMAT("hello", "%s", "hello");
  FORMAT("  hi", "%4s", "hi");
  FORMAT("hi  |", "%-4s|", "hi");
  FORMAT("he", "%.2s", "hello");
  FORMAT("0x10", "%p", (void *)16);
  FORMAT("abc", "abc%n", &position);
  check("%n", position == 3);
  /* Each %n stores only the size its length modifier names. */
  union {
    signed char byte[2];
    long whole;
    long long longer;
  } stored;
  stored.byte[1] = 0x55;
  FORMAT("abcd", "abcd%hhn", &stored.byte[0]);
  check("%hhn", stored.byte[0] == 4 && stored.byte[1] == 0x55);
  stored.whole = 0x11112222L;
  FORMAT("abcde", "abcde%ln", &stored.whole);
  check("%ln", stored.whole == 5);
  stored.longer = 0x1111222233334444LL;
  FORMAT("abcdef", "abcdef%lln", &stored.longer);
  check("%lln", stored.longer == 6);
}

static void test_floats(void) {
  FORMAT("1.500000", "%f", 1.5);
  FORMAT("-1.500000", "%f", -1.5);
  FORMAT("0.000000", "%f", 0.0);
  FORMAT("0.00", "%.2f", 0.0004);
  FORMAT("0.05", "%.2f", 0.05);
  FORMAT("123.46", "%.2f", 123.456);
  FORMAT("3", "%.0f", 2.5 + 0.25);
  FORMAT("3.", "%#.0f", 3.0);
  FORMAT("   1.50", "%7.2f", 1.5);
  FORMAT("0001.50", "%07.2f", 1.5);
  FORMAT("-001.50", "%07.2f", -1.5);
  FORMAT("+1.50", "%+.2f", 1.5);
  FORMAT("1.5", "%.1f", (double)1.5f);
  FORMAT("1.500000e+00", "%e", 1.5);
  FORMAT("1.50E+03", "%.2E", 1500.0);
  FORMAT("2.50e-10", "%.2e", 2.5e-10);
  FORMAT("0.000000e+00", "%e", 0.0);
  FORMAT("1e+01", "%.0e", 10.0);
  FORMAT("1.5", "%g", 1.5);
  FORMAT("100000", "%g", 100000.0);
  FORMAT("1e+06", "%g", 1000000.0);
  FORMAT("0.0001", "%g", 0.0001);
  FORMAT("1e-05", "%g", 0.00001);
  FORMAT("0", "%g", 0.0);
  FORMAT("1.50000", "%#g", 1.5);
  FORMAT("1.5E+10", "%G", 1.5e10);
  FORMAT("1.5 2", "%g %d", 1.5, 2);
  FORMAT("7 1.5 8", "%d %g %d", 7, 1.5, 8);
}

static void test_bounds(void) {
  char text[8];
  char *allocated;
  memset(text, 'x', sizeof text);
  check("truncated count", snprintf(text, 4, "%s", "abcdef") == 6);
  check("truncated text", strcmp(text, "abc") == 0);
  check("not past the bound", text[4] == 'x');
  check("no room", snprintf(text, 0, "%d", 12345) == 5);
  check("one byte", snprintf(text, 1, "%d", 12345) == 5 && text[0] == '\0');
  check("sprintf count", sprintf(text, "%d", 123) == 3);
  check("sprintf text", strcmp(text, "123") == 0);
  check("asprintf", asprintf(&allocated, "%d-%s", 7, "x") == 3);
  check("asprintf text", strcmp(allocated, "7-x") == 0);
  free(allocated);
}

static void test_stdio(void) {
  static const char name[] = "cmp.tmp";
  char *line = NULL;
  size_t size = 0;
  fpos_t position;
  FILE *file = fopen(name, "wb+");
  if (file == NULL) {
    fail("fopen wb+", strerror(errno));
    return;
  }
  check("fprintf count", fprintf(file, "one\ntwo%d\nlast", 2) == 13);
  rewind(file);
  check("getline 1", getline(&line, &size, file) == 4);
  check("getline text", strcmp(line, "one\n") == 0);
  check("fgetpos", fgetpos(file, &position) == 0 && position == 4);
  check("getline 2", getline(&line, &size, file) == 5);
  check("fsetpos", fsetpos(file, &position) == 0);
  check("(getc)", (getc)(file) == 't');
  check("(ferror)", (ferror)(file) == 0);
  check("(fileno)", (fileno)(file) > 2);
  fclose(file);
  file = fopen(name, "rb");
  check("fopen rb", file != NULL);
  fclose(file);
  check("remove", remove(name) == 0);
  check("removed", access(name, F_OK) < 0);
  check("mkdir", mkdir(name, 0700) == 0);
  check("remove directory", remove(name) == 0 && access(name, F_OK) < 0);
  free(line);

  /* Unbuffered output goes through a temporary buffer when it fits, and is
     written directly when it does not. */
  file = fopen("/dev/null", "w");
  check("fopen null", file != NULL);
  setbuf(file, NULL);
  check("unbuffered short", fprintf(file, "%5s", "x") == 5);
  check("unbuffered long", fprintf(file, "%300s", "x") == 300);
  check("unbuffered flag", (file->_flags & __SNBF) != 0);
  fclose(file);

  /* A count that wraps past INT_MAX must not write from the temporary buffer.
     The width is volatile so that GCC does not reject the format. */
  static volatile int wide = 20000;
  file = fopen(name, "w+");
  check("fopen w+", file != NULL);
  setbuf(file, NULL);
  fprintf(file, "%*s%*s", wide, "", wide, "");
  rewind(file);
  long total = 0, others = 0;
  int c;
  while ((c = getc(file)) != EOF) {
    total++;
    if (c != ' ') others++;
  }
  check("unbuffered wrap", total == 40000 && others == 0);
  /* A line longer than SSIZE_MAX fails, and the buffer size does not wrap. */
  rewind(file);
  static volatile size_t largest = (size_t)SSIZE_MAX + 1;
  size = largest;
  line = malloc(size);
  check("getline buffer", line != NULL);
  errno = 0;
  check("getline too long", getline(&line, &size, file) == -1 && errno == ENOMEM);
  check("getline size", size == (size_t)SSIZE_MAX + 1);
  free(line);
  fclose(file);
  remove(name);
}

static void test_ctype(void) {
  check("toupper", toupper('a') == 'A');
  check("toupper digit", toupper('1') == '1');
  check("tolower", tolower('Q') == 'q');
  check("tolower other", tolower('!') == '!');
  check("isprint", isprint('a') && !isprint('\n'));
  check("(isprint)", (isprint)('a') && !(isprint)('\n'));
  check("isblank", isblank('\t') && !isblank('a'));
  check("(isdigit)", (isdigit)('7') && !(isdigit)('a'));
  check("isxdigit", isxdigit('f') && !isxdigit('g'));
}

static void test_stdlib(void) {
  char *end;
  check("abs", abs(-5) == 5 && labs(-70000L) == 70000L && llabs(-5LL) == 5);
  const div_t quotient = div(-7, 2);
  check("div", quotient.quot == -3 && quotient.rem == -1);
  const ldiv_t long_quotient = ldiv(100000L, 7L);
  check("ldiv", long_quotient.quot == 14285L && long_quotient.rem == 5);
  check("strtol", strtol("  -123x", &end, 10) == -123 && *end == 'x');
  check("strtoll", strtoll("-9000000000", &end, 10) == -9000000000LL);
  check("strtoll hex", strtoll("0x10", NULL, 0) == 16);
  check("strtoll octal", strtoll("010", NULL, 0) == 8);
  check("strtoull", strtoull("18446744073709551615", NULL, 10) == ULLONG_MAX);
  errno = 0;
  check("strtoll over", strtoll("9223372036854775808", NULL, 10) == LLONG_MAX &&
                            errno == ERANGE);
  errno = 0;
  check("strtoll under", strtoll("-9223372036854775809", NULL, 10) == LLONG_MIN &&
                             errno == ERANGE);
  errno = 0;
  check("strtoll min", strtoll("-9223372036854775808", NULL, 10) == LLONG_MIN &&
                           errno == 0);
  check("strtoull over", strtoull("18446744073709551616", NULL, 10) == ULLONG_MAX &&
                             errno == ERANGE);
  errno = 0;
  check("strtoull wrap", strtoull("36893488147419103232", NULL, 10) == ULLONG_MAX &&
                             errno == ERANGE);
  errno = 0;
  check("strtoll base", strtoll("12", &end, 1) == 0 && errno == EINVAL);
  check("atoll", atoll("1234567890123") == 1234567890123LL);
  check("strtod", strtod("12.5e1x", &end) == 125.0 && *end == 'x');
  check("strtod none", strtod("abc", &end) == 0 && *end == 'a');
  check("strtod bare e", strtod("1e", &end) == 1.0 && *end == 'e');
  void *block = realloc(NULL, 16);
  check("realloc null", block != NULL);
  free(block);
  free(NULL);
  errno = 0;
  check("reallocarray over", reallocarray(NULL, 32768U, 4) == NULL && errno == ENOMEM);
  check("setlocale", strcmp(setlocale(LC_ALL, ""), "C") == 0);
  check("setlocale POSIX", strcmp(setlocale(LC_NUMERIC, "POSIX"), "C") == 0);
  check("setlocale category", setlocale(99, "C") == NULL);
  check("setlocale other", setlocale(LC_ALL, "fr_FR") == NULL);
  check("localeconv", localeconv()->decimal_point[0] == '.');
  check("localeconv fields", localeconv()->frac_digits == CHAR_MAX &&
                                 *localeconv()->currency_symbol == '\0');
  static char assignment[] = "COMPAT_VALUE=7";
  check("putenv", putenv(assignment) == 0);
  check("getenv", strcmp(getenv("COMPAT_VALUE"), "7") == 0);
  assignment[sizeof assignment - 2] = '8';
  check("putenv keeps", strcmp(getenv("COMPAT_VALUE"), "8") == 0);
  check("setenv keep", setenv("COMPAT_VALUE", "9", 0) == 0);
  check("setenv kept", strcmp(getenv("COMPAT_VALUE"), "8") == 0);
  check("setenv", setenv("COMPAT_VALUE", "9", 1) == 0);
  check("setenv value", strcmp(getenv("COMPAT_VALUE"), "9") == 0);
  check("putenv unchanged", strcmp(assignment, "COMPAT_VALUE=8") == 0);
  check("setenv new", setenv("COMPAT_OTHER", "x", 0) == 0);
  check("setenv new value", strcmp(getenv("COMPAT_OTHER"), "x") == 0);
  errno = 0;
  check("setenv name", setenv("A=B", "x", 1) == -1 && errno == EINVAL);
  check("unsetenv", unsetenv("COMPAT_VALUE") == 0 && getenv("COMPAT_VALUE") == NULL);
  check("unsetenv other", unsetenv("COMPAT_OTHER") == 0 && getenv("COMPAT_OTHER") == NULL);
  errno = 0;
  check("unsetenv name", unsetenv("A=B") == -1 && errno == EINVAL);
}

static int compare_ints(const void *left, const void *right) {
  const int a = *(const int *)left;
  const int b = *(const int *)right;
  return (a > b) - (a < b);
}

static void test_search(void) {
  int values[] = {5, 1, 4, 2, 3};
  const int present = 4;
  const int absent = 9;
  qsort(values, 5, sizeof(int), compare_ints);
  check("qsort", values[0] == 1 && values[4] == 5);
  const int *found = bsearch(&present, values, 5, sizeof(int), compare_ints);
  check("bsearch", found != NULL && *found == 4);
  check("bsearch absent",
        bsearch(&absent, values, 5, sizeof(int), compare_ints) == NULL);
}

static void test_string(void) {
  char text[16];
  char tokens[] = "a,b;c";
  char *state;
  check("memmove", memmove(strcpy(text, "abcde") + 1, text, 4) == text + 1);
  check("memmove text", strcmp(text, "aabcd") == 0);
  check("stpcpy", stpcpy(text, "xy") == text + 2);
  check("strnlen", strnlen("abc", 2) == 2 && strnlen("abc", 3) == 3);
  check("strlcpy", strlcpy(text, "abcdef", 4) == 6 && !strcmp(text, "abc"));
  check("strlcat", strlcat(text, "de", 16) == 5 && !strcmp(text, "abcde"));
  char *copy = strndup("abcdef", 3);
  check("strndup", strcmp(copy, "abc") == 0);
  free(copy);
  check("strtok_r 1", !strcmp(strtok_r(tokens, ",;", &state), "a"));
  check("strtok_r 2", !strcmp(strtok_r(NULL, ",;", &state), "b"));
  check("strtok_r 3", !strcmp(strtok_r(NULL, ",;", &state), "c"));
  check("strtok_r end", strtok_r(NULL, ",;", &state) == NULL);
  check("strcoll", strcoll("a", "b") < 0);
  check("strerror", strlen(strerror(ENOENT)) > 0);
}

/* A block allocated after each step proves that the allocator survived it, as
   native code's damage shows only in later calls. GCC knows the allocation
   functions, so sizes and results go through volatile objects, which it cannot
   fold. */
static void *volatile allocated;
static volatile size_t zero_size = 0;

static void test_allocator(void) {
  static volatile size_t huge = SIZE_MAX;
  enum { BLOCKS = 40, BLOCK_SIZE = 64 };
  char *blocks[BLOCKS];
  char *block = NULL;
  free(NULL);
  for (int i = 0; i < BLOCKS; i++) {
    block = realloc(NULL, BLOCK_SIZE);
    check("realloc null", block != NULL);
    blocks[i] = block;
    block[0] = i;
    block[BLOCK_SIZE - 1] = i;
    free(NULL);
  }
  for (int i = 0; i < BLOCKS; i++) {
    check("block kept", blocks[i][0] == i && blocks[i][BLOCK_SIZE - 1] == i);
    free(blocks[i]);
  }
  block = malloc(zero_size);
  check("malloc zero", block != NULL);
  block = realloc(block, 8);
  check("realloc from zero", block != NULL);
  block = realloc(block, zero_size);
  check("realloc to zero", block != NULL);
  free(block);
  block = calloc(zero_size, 8);
  check("calloc zero", block != NULL);
  free(block);
  errno = 0;
  allocated = calloc(huge, 2);
  check("calloc overflow", allocated == NULL && errno == ENOMEM);
  block = calloc(4, 2);
  check("calloc clears", block != NULL && block[0] == 0 && block[7] == 0);
  free(block);
  void (*const release)(void *) = free;
  release(malloc(4));

  /* Sizes near SIZE_MAX fail, rather than wrap to a small block. */
  errno = 0;
  allocated = malloc(huge);
  check("malloc huge", allocated == NULL && errno == ENOMEM);
  allocated = malloc(huge - 3);
  check("malloc huge minus", allocated == NULL);
  /* A failed realloc keeps the block. */
  block = malloc(16);
  check("realloc block", block != NULL);
  memset(block, 'k', 16);
  char *const guard = malloc(16);
  errno = 0;
  char *const failed = realloc(block, huge - 5535);
  check("realloc fails", failed == NULL && errno == ENOMEM);
  if (failed == NULL) check("realloc kept", block[0] == 'k' && block[15] == 'k');
  char *const after = malloc(16);
  check("realloc not freed", after != NULL && after != block);
  free(after);
  free(guard);
  char *const grown = failed == NULL ? realloc(block, 4000) : NULL;
  check("realloc grows", grown != NULL && grown[0] == 'k' && grown[15] == 'k');
  free(grown);
  /* Native libc members allocate with the same allocator. */
  free(strdup("native"));
  block = malloc(8);
  check("after native", block != NULL);
  free(block);
}

static void test_posix_additions(void) {
  char text[8];
  const char *wide_source = "ab";
  wchar_t wide[4];
  mbstate_t state = {0};
  struct rlimit limit;
  struct tms clock_times;
  check("EILSEQ", EILSEQ != 0);
  check("S_ISLNK", S_ISLNK(S_IFLNK) && !S_ISLNK(S_IFREG));
  check("S_ISFIFO", S_ISFIFO(S_IFIFO) && !S_ISFIFO(S_IFDIR));
  check("S_ISSOCK", S_ISSOCK(S_IFSOCK) && !S_ISSOCK(S_IFREG));
  memset(text, 'x', sizeof text);
  check("stpncpy end", stpncpy(text, "ab", 4) == text + 2);
  check("stpncpy pads", text[2] == '\0' && text[3] == '\0' && text[4] == 'x');
  check("strsignal", strcmp(strsignal(SIGINT), "Interrupt") == 0);
  check("strsignal unknown", strcmp(strsignal(99), "Unknown signal 99") == 0);
  check("getpgrp", getpgrp() > 0);
  check("setpgid", setpgid(0, getpgrp()) == 0);
  gid_t groups[NGROUPS];
  const int group_count = getgroups(0, NULL);
  check("getgroups count", group_count >= 0);
  check("getgroups list", getgroups(NGROUPS, groups) == group_count);
  check("usleep", usleep(1000) == 0);
  check("sigblock", sigblock(0L) >= 0);
  check("sigsetmask", sigsetmask(sigblock(0L)) >= 0);
  check("getrlimit", getrlimit(RLIMIT_CORE, &limit) == 0);
  check("rlim_t", sizeof(rlim_t) == sizeof limit.rlim_cur);
  check("times", times(&clock_times) == 0);
  check("htons", htons(0x0102) == 0x0201);
  check("ntohl", ntohl(htonl(0x01020304L)) == 0x01020304L);
  check("wait3 none", wait3(NULL, WNOHANG, NULL) <= 0);
  check("WIFCONTINUED", !WIFCONTINUED(0177 | SIGCONT << 8));
  check("_POSIX_VERSION", _POSIX_VERSION == 198808L);
  check("getdtablesize", getdtablesize() > STDERR_FILENO);
  check("siginterrupt", siginterrupt(SIGINT, 0) == 0);
  socklen_t address_size = sizeof(struct sockaddr_in);
  check("socklen_t", address_size == sizeof(struct sockaddr_in));
  struct timespec no_wait = {0, 0};
  fd_set none;
  FD_ZERO(&none);
  sigset_t mask = 0;
  check("pselect", pselect(0, &none, NULL, NULL, &no_wait, &mask) == 0);
  tzset();
  if (isatty(STDIN_FILENO)) check("tcgetpgrp", tcgetpgrp(STDIN_FILENO) > 0);

  check("mbsinit", mbsinit(&state));
  check("mbrtowc", mbrtowc(&wide[0], "\251", 1, &state) == 1 && wide[0] == 0251);
  check("mbrtowc end", mbrtowc(&wide[0], "", 1, &state) == 0);
  check("mbrlen", mbrlen("a", 1, &state) == 1);
  check("wcrtomb", wcrtomb(text, L'a', &state) == 1 && text[0] == 'a');
  check("wcrtomb range", wcrtomb(text, 300, &state) == (size_t)-1 && errno == EILSEQ);
  check("mbsrtowcs", mbsrtowcs(wide, &wide_source, 4, &state) == 2);
  check("mbsrtowcs done", wide_source == NULL && wide[1] == L'b' && wide[2] == 0);
  check("wcschr", wcschr(wide, L'b') == &wide[1] && wcschr(wide, L'z') == NULL);
  check("wcslen", wcslen(wide) == 2);
  check("wcwidth", wcwidth(L'a') == 1 && wcwidth(1) == -1 && wcwidth(0) == 0);
  check("iswalpha", iswalpha(L'a') && !iswalpha(L'1') && !iswalpha(300));
  check("iswblank", iswblank(L' ') && !iswblank(L'a'));
  check("towupper", towupper(L'a') == L'A' && towupper(300) == 300);
  check("wctype", iswctype(L'7', wctype("digit")) && !iswctype(L'a', wctype("digit")));
  check("wctype none", wctype("nothing") == 0 && !iswctype(L'a', 0));
  check("getopt declared", opterr == 1);
  check("WCOREDUMP", WCOREDUMP(0200 | SIGQUIT) && !WCOREDUMP(SIGQUIT));
  check("nice", nice(0) != -1);
  check("seteuid", seteuid(geteuid()) == 0 && setegid(getegid()) == 0);
  check("setgroups", setgroups(group_count, groups) == 0 || errno == EPERM);
}

/* Each row: path, basename, dirname. */
static const char *const path_parts[][3] = {
  {"/usr/lib", "lib", "/usr"}, {"/usr/", "usr", "/"}, {"usr", "usr", "."},
  {"/", "/", "/"}, {"//", "/", "/"}, {"", ".", "."}, {"a//b//", "b", "a"},
  {"/a", "a", "/"},
};

static void test_libgen(void) {
  char path[16];
  for (size_t i = 0; i < sizeof path_parts / sizeof path_parts[0]; i++) {
    strcpy(path, path_parts[i][0]);
    check(path_parts[i][0], strcmp(basename(path), path_parts[i][1]) == 0);
    strcpy(path, path_parts[i][0]);
    check(path_parts[i][0], strcmp(dirname(path), path_parts[i][2]) == 0);
  }
  check("basename null", strcmp(basename(NULL), ".") == 0);
  check("dirname null", strcmp(dirname(NULL), ".") == 0);
}

static void test_declarations(void) {
  check("declarations",
        zero_bytes && close_directory && network_by_address &&
            network_by_name && network_entry && protocol_by_number &&
            protocol_entry && service_entry && set_password_open &&
            set_password_file && database_order);
}

static void test_high_bytes(void) {
  static volatile char high = '\251';
  char with_high[] = "x?y";
  char with_low[] = "xcy";
  with_high[1] = high;
  check("strcmp unsigned", strcmp(with_high, with_low) > 0);
  check("strcmp equal", strcmp(with_high, with_high) == 0);
  check("strcmp shorter", strcmp("x", with_low) < 0);
  check("strncmp unsigned", strncmp(with_low, with_high, 2) < 0);
  check("strncmp bound", strncmp(with_low, with_high, 1) == 0);
  check("strncmp none", strncmp(with_low, with_high, 0) == 0);
  check("memcmp unsigned", memcmp(with_high, with_low, 2) > 0);
  check("memcmp none", memcmp(with_high, with_low, 0) == 0);
  check("memchr high", memchr(with_high, 0251, 3) == with_high + 1);
  check("memchr negative", memchr(with_high, -87, 3) == with_high + 1);
  check("memchr bound", memchr(with_high, 'y', 2) == NULL);
  char copied[3];
  check("memccpy high", memccpy(copied, with_high, 0251, 3) == copied + 2);
  check("memccpy bound", memccpy(copied, with_high, 'y', 2) == NULL);
}

/* Counts of 32768 and more, which native memset and memcpy treat as negative. The
   count is volatile so that GCC calls the functions. */
static void test_large_counts(void) {
  static volatile size_t large = 32768U;
  unsigned char *block = malloc(large + 1);
  if (block == NULL) {
    fail("large block", "no memory");
    return;
  }
  memset(block, 'x', large + 1);
  check("memset large", block[0] == 'x' && block[large] == 'x');
  memset(block, 0, large + 1);
  check("memset large zero", block[0] == 0 && block[large] == 0);
  /* Compat memcpy is native bcopy, which allows overlap. */
  block[0] = 'a';
  block[large] = 'z';
  memcpy(block + 1, block, large);
  check("memcpy large", block[1] == 'a' && block[large] == 0);
  free(block);
}

static void test_math(void) {
  check("fmod", fmod(7.5, 2.0) == 1.5);
  check("fmod negative", fmod(-7.5, 2.0) == -1.5);
  check("fmod large", fmod(1.0e15, 7.0) == 6.0);
  check("fmod small", fmod(1.0, 2.0) == 1.0);
  check("trunc", trunc(2.75) == 2.0 && trunc(-2.75) == -2.0);
  check("round", round(2.5) == 3.0 && round(-2.5) == -3.0 && round(2.25) == 2.0);
  check("copysign", copysign(2.0, -1.0) == -2.0 && copysign(-2.0, 1.0) == 2.0);
  check("sqrt", sqrt(16.0) == 4.0);
  check("floor", floor(-1.5) == -2.0 && ceil(1.5) == 2.0);
  check("isnan", !isnan(1.0) && isfinite(1.0));
  int evaluated = 0;
  check("isfinite once", isfinite((double)++evaluated) && !isinf((double)++evaluated) &&
                             !isnan((double)++evaluated) && evaluated == 3);
}

static jmp_buf jump_target;

/* Calls through GCC frames, unlike the native csv frames longjmp may expect. */
__attribute__((noinline)) static void jump_inner(int value) {
  longjmp(jump_target, value);
}

__attribute__((noinline)) static int jump_outer(int value) {
  const int local = value + 1;
  jump_inner(value);
  return local;
}

/* Use every register that a callee must save, then jump past this frame. */
__attribute__((noinline)) static void clobber_and_jump(int value) {
  volatile int source = value;
  register int first = source + 1;
  register int second = source + 2;
  register int third = source + 3;
  register int fourth = source + 4;
  for (int i = 0; i < source; i++) {
    first += second;
    second += third;
    third += fourth;
    fourth += first;
  }
  if (first + second + third + fourth != 0) longjmp(jump_target, value);
  longjmp(jump_target, value + 1);
}

__attribute__((noinline)) static int catch_jump(int value) {
  if (setjmp(jump_target) == 0) clobber_and_jump(value);
  return 1;
}

/* Native longjmp fails this, as it restores registers from csv frames. */
static void test_longjmp_registers(void) {
  volatile int source = 100;
  register int first = source + 1;
  register int second = source + 2;
  register int third = source + 3;
  for (int i = 0; i < 3; i++) {
    check("longjmp returns", catch_jump(i + 5) == 1);
    check("longjmp first", first == source + 1);
    check("longjmp second", second == source + 2);
    check("longjmp third", third == source + 3);
  }
}

static void test_setjmp(void) {
  volatile int kept = 1234;
  register int in_register = 77;
  const int result = setjmp(jump_target);
  if (result == 0) {
    kept = 5678;
    jump_outer(3);
    fail("longjmp", "returned");
    return;
  }
  check("longjmp value", result == 3);
  check("longjmp local", kept == 5678);
  check("longjmp register", in_register == 77);
}

/* sigsetjmp evaluates its second argument, and siglongjmp restores the signal
   mask only if sigsetjmp saved it. */
static void test_sigsetjmp(void) {
  static sigjmp_buf target;
  const long original = sigblock(0L);
  volatile int counter = 0;
  if (sigsetjmp(target, ++counter) == 0) {
    sigblock(sigmask(SIGUSR2));
    siglongjmp(target, 1);
  }
  check("sigsetjmp argument", counter == 1);
  check("siglongjmp restores", sigblock(0L) == original);
  if (sigsetjmp(target, 0) == 0) {
    sigblock(sigmask(SIGUSR2));
    siglongjmp(target, 1);
  }
  check("siglongjmp keeps", sigblock(0L) == (original | sigmask(SIGUSR2)));
  sigsetmask(original);
  if (_setjmp(target) == 0) {
    sigblock(sigmask(SIGUSR2));
    _longjmp(target, 1);
  }
  check("_longjmp keeps", sigblock(0L) == (original | sigmask(SIGUSR2)));
  sigsetmask(original);
}

static volatile sig_atomic_t signal_seen;

static void on_signal(int number) { signal_seen = number; }

static void test_signals(void) {
  struct sigaction action;
  struct sigaction previous;
  check("signal", signal(SIGUSR1, on_signal) != SIG_ERR);
  check("raise", raise(SIGUSR1) == 0);
  check("handler", signal_seen == SIGUSR1);
  signal(SIGUSR1, SIG_DFL);
  action.sa_handler = on_signal;
  action.sa_flags = 0;
  sigemptyset(&action.sa_mask);
  signal_seen = 0;
  check("sigaction", sigaction(SIGUSR2, &action, &previous) == 0);
  check("kill", kill(getpid(), SIGUSR2) == 0);
  check("sigaction handler", signal_seen == SIGUSR2);
  check("previous", previous.sa_handler == SIG_DFL);
  sigaction(SIGUSR2, &previous, NULL);
}

static void test_process(void) {
  int status = 0;
  char path[PATH_MAX];
  struct stat info;
  const pid_t child = fork();
  if (child == 0) _exit(3);
  check("fork", child > 0);
  check("wait", wait(&status) == child);
  check("WIFEXITED", WIFEXITED(status));
  check("WEXITSTATUS", WEXITSTATUS(status) == 3);
  check("getcwd", getcwd(path, sizeof path) == path && path[0] == '/');
  errno = 0;
  check("getcwd short", getcwd(path, 1) == NULL && errno == ERANGE);
  errno = 0;
  check("getcwd zero", getcwd(path, 0) == NULL && errno == EINVAL);
  check("stat", stat(".", &info) == 0 && S_ISDIR(info.st_mode));
  errno = 0;
  check("sysconf", sysconf(_SC_OPEN_MAX) == 30 && sysconf(999) == -1 && errno == EINVAL);
  check("lseek", lseek(0, 0L, SEEK_CUR) >= -1L);

  DIR *directory = opendir(".");
  bool saw_self = false;
  check("opendir", directory != NULL);
  for (const struct dirent *entry; (entry = readdir(directory)) != NULL;)
    if (strcmp(entry->d_name, ".") == 0) saw_self = true;
  check("readdir", saw_self);
  check("closedir", closedir(directory) == 0);
  check("getpwuid", getpwuid(getuid()) != NULL);
}

static void test_time(void) {
  time_t now = time(NULL);
  struct tm parts = *localtime(&now);
  struct timespec spec;
  struct timespec pause_time = {0, 20000000L};
  struct timeval before;
  struct timeval after;
  check("time", now > 0);
  check("mktime", mktime(&parts) == now);
  check("clock_gettime", clock_gettime(CLOCK_REALTIME, &spec) == 0);
  check("clock_gettime value", spec.tv_sec >= now);
  check("clock", clock() >= 0);
  check("difftime", difftime((time_t)70000L, (time_t)5L) == 69995.0);
  check("gettimeofday", gettimeofday(&before, NULL) == 0);
  check("nanosleep", nanosleep(&pause_time, NULL) == 0);
  check("gettimeofday 2", gettimeofday(&after, NULL) == 0);
  check("time moves", after.tv_sec >= before.tv_sec);
}

static_assert(ECHO == 0x0001, "POSIX ECHO after sys/ioctl.h");

static void test_terminal(void) {
  struct termios original;
  struct termios changed;
  struct termios read_back;
  struct sgttyb driver_mode;
  /* The flag in sg_flags. ECHO here is the POSIX flag. */
  enum { SGTTY_ECHO = 0x0008 };
  if (!isatty(STDIN_FILENO)) return;
  check("tcgetattr", tcgetattr(STDIN_FILENO, &original) == 0);
  changed = original;
  changed.c_lflag &= ~(ECHO | ICANON);
  changed.c_cc[VMIN] = 0;
  changed.c_cc[VTIME] = 1;
  check("tcsetattr", tcsetattr(STDIN_FILENO, TCSANOW, &changed) == 0);
  check("read back", tcgetattr(STDIN_FILENO, &read_back) == 0);
  check("driver mode", ioctl(STDIN_FILENO, TIOCGETP, &driver_mode) == 0);
  tcsetattr(STDIN_FILENO, TCSANOW, &original);
  check("driver echo off", !(driver_mode.sg_flags & SGTTY_ECHO));
  check("cbreak", !(read_back.c_lflag & ICANON) && (read_back.c_lflag & ISIG));
  check("no echo", !(read_back.c_lflag & ECHO));
  check("VTIME stored", read_back.c_cc[VTIME] == 1 && read_back.c_cc[VMIN] == 0);
  check("restored", tcgetattr(STDIN_FILENO, &read_back) == 0 &&
                        read_back.c_lflag == original.c_lflag);
  cfmakeraw(&changed);
  check("cfmakeraw", !(changed.c_lflag & (ISIG | ICANON)));
  check("speed", cfgetospeed(&original) == original.c_ospeed);
}

static void test_wrappers(void) {
  static const char base[] = "cmpdb";
  char key_text[] = "key";
  char value_text[] = "value";
  struct in_addr address = inet_makeaddr(10L, 83L);
  check("inet_makeaddr", strcmp(inet_ntoa(address), "10.0.0.83") == 0);
  DBM *database = dbm_open(base, O_RDWR | O_CREAT, 0600);
  if (database == NULL) {
    fail("dbm_open", strerror(errno));
    return;
  }
  datum key = {key_text, 3};
  datum value = {value_text, 5};
  check("dbm_store", dbm_store(database, key, value, DBM_REPLACE) == 0);
  datum found = dbm_fetch(database, key);
  check("dbm_fetch", found.dsize == 5 && !memcmp(found.dptr, "value", 5));
  datum first = dbm_firstkey(database);
  check("dbm_firstkey", first.dsize == 3 && !memcmp(first.dptr, "key", 3));
  datum next = dbm_nextkey(database);
  check("dbm_nextkey", next.dptr == NULL);
  dbm_close(database);
  unlink("cmpdb.dir");
  unlink("cmpdb.pag");
}

static void print_result(void) {
  if (failures == 0)
    printf("compat: ok\n");
  else
    printf("compat: %d failed\n", failures);
}

int main(void) {
  assert(sizeof(int) == 2);
  check("atexit", atexit(print_result) == 0);
  test_integers();
  test_others();
  test_floats();
  test_bounds();
  test_stdio();
  test_ctype();
  test_stdlib();
  test_search();
  test_string();
  test_declarations();
  test_high_bytes();
  test_large_counts();
  test_posix_additions();
  test_libgen();
  test_allocator();
  test_math();
  test_setjmp();
  test_sigsetjmp();
  test_longjmp_registers();
  test_signals();
  test_process();
  test_time();
  test_terminal();
  test_wrappers();
  return failures != 0;
}
