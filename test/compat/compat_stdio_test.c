/* Checks the compat stdio, floating point printf, scanf, and err functions, apart
   from compat_test.c so that each program fits 64K at -O0. */

#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "check.h"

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

/* The scanf family stores through the type each length modifier names. Guard
   bytes around the stores show any that are too wide. */
static void test_scanf(void) {
  union {
    signed char byte[2];
    short half;
    long whole;
    long long longer;
    unsigned char raw[8];
  } stored;
  stored.byte[1] = 0x55;
  check("sscanf %hhd", sscanf("-7", "%hhd", &stored.byte[0]) == 1 &&
                           stored.byte[0] == -7 && stored.byte[1] == 0x55);
  stored.longer = 0;
  check("sscanf %lld", sscanf("-9000000000", "%lld", &stored.longer) == 1 &&
                           stored.longer == -9000000000LL);
  stored.longer = 0;
  check("sscanf %llx", sscanf("123456789abcdef0", "%llx", &stored.longer) == 1 &&
                           stored.longer == 0x123456789abcdef0LL);
  stored.longer = 0;
  check("sscanf %jd", sscanf("12345", "%jd", &stored.longer) == 1 &&
                          stored.longer == 12345);
  stored.whole = 0;
  check("sscanf %ld", sscanf("70000", "%ld", &stored.whole) == 1 &&
                          stored.whole == 70000L);
  stored.longer = 0x1111111111111111LL;
  check("sscanf %hd", sscanf("-2", "%hd", &stored.half) == 1 && stored.half == -2 &&
                          stored.raw[sizeof(short)] == 0x11);
  size_t size = 0;
  check("sscanf %zu", sscanf("65535", "%zu", &size) == 1 && size == 65535U);
  int first = 0, second = 0, position = 0;
  check("sscanf %i", sscanf("0x1F 010", "%i %i", &first, &second) == 2 &&
                         first == 31 && second == 8);
  check("sscanf %n", sscanf("  12 x", "%d%n", &first, &position) == 1 && position == 4);
  check("sscanf suppress", sscanf("1 2", "%*d %d", &first) == 1 && first == 2);
  check("sscanf width", sscanf("12345", "%2d%d", &first, &second) == 2 &&
                            first == 12 && second == 345);
  check("sscanf mismatch", sscanf("1;2", "%d,%d", &first, &second) == 1);
  check("sscanf empty", sscanf("", "%d", &first) == EOF);
  check("sscanf not number", sscanf("x", "%d", &first) == 0);
  check("sscanf bare prefix", sscanf("0x", "%x", &first) == 0);
  char word[8];
  char rest[8];
  check("sscanf %s", sscanf("  hello world", "%7s %7s", word, rest) == 2 &&
                         strcmp(word, "hello") == 0 && strcmp(rest, "world") == 0);
  check("sscanf %[", sscanf("one,two", "%7[^,],%7s", word, rest) == 2 &&
                         strcmp(word, "one") == 0 && strcmp(rest, "two") == 0);
  check("sscanf %c", sscanf("ab", "%c%c", &word[0], &word[1]) == 2 && word[0] == 'a' &&
                         word[1] == 'b');
  double value = 0;
  float single = 0;
  check("sscanf %lf", sscanf("-2.25e2 .5", "%lf %f", &value, &single) == 2 &&
                          value == -225.0 && single == 0.5f);
  check("sscanf bare exponent", sscanf("1e x", "%lf", &value) == 0);
}

static void test_fscanf(void) {
  static const char name[] = "cmpscan.tmp";
  FILE *file = fopen(name, "w+");
  if (file == NULL) {
    fail("fopen scan", strerror(errno));
    return;
  }
  fputs("42 -9000000000 tail\n", file);
  rewind(file);
  int number = 0;
  long long large = 0;
  check("fscanf", fscanf(file, "%d %lld", &number, &large) == 2 && number == 42 &&
                      large == -9000000000LL);
  check("fscanf pushback", getc(file) == ' ');
  char word[8];
  check("fscanf rest", fscanf(file, "%7s", word) == 1 && strcmp(word, "tail") == 0);
  check("fscanf end", fscanf(file, "%d", &number) == EOF);
  fclose(file);
  remove(name);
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
  FORMAT("0x1.8p+0 12", "%a %d", 1.5, 12);
  FORMAT("-0X1.8P+1", "%A", -3.0);
  FORMAT("0x0p+0", "%a", 0.0);
  FORMAT("0x1.000p-4", "%.3a", 0.0625);
  FORMAT("0x2p+0", "%.0a", 1.96875);
  FORMAT("0x1.80000000000000000p+0", "%.17a", 1.5);
  FORMAT("  0x1p+1", "%8a", 2.0);
  FORMAT("0x0001p+1", "%09a", 2.0);
  FORMAT("1.500000000000000000000000000000000000000000000000000000000000",
         "%.60f", 1.5);
  FORMAT("1.50000000000000000000000000000000000000000000000e+00", "%.47e", 1.5);
  FORMAT("1.5", "%.60g", 1.5);
}

/* Whether text ends with suffix. */
static bool ends_with(const char *text, const char *suffix) {
  const size_t length = strlen(text);
  const size_t suffix_length = strlen(suffix);
  return length >= suffix_length &&
         strcmp(text + length - suffix_length, suffix) == 0;
}

static void test_err(void) {
  static const char name[] = "cmperr.tmp";
  char line[80];
  int status = 0;
  const int saved = dup(STDERR_FILENO);
  const int output = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0600);
  if (saved < 0 || output < 0) {
    fail("err output", strerror(errno));
    return;
  }
  dup2(output, STDERR_FILENO);
  errno = ENOENT;
  warn("w%d", 1);
  warnx("x=%.1f n=%lld", 1.5, 123456789012LL);
  fflush(stdout);
  const pid_t child = fork();
  if (child == 0) {
    /* Output from the exit handler goes to the file too, after the message. */
    dup2(output, STDOUT_FILENO);
    errx(3, "e%s", "x");
  }
  dup2(saved, STDERR_FILENO);
  close(saved);
  close(output);
  check("errx fork", child > 0 && wait(&status) == child);
  check("errx status", WIFEXITED(status) && WEXITSTATUS(status) == 3);
  FILE *file = fopen(name, "r");
  if (file == NULL) {
    fail("err read", strerror(errno));
    return;
  }
  check("warn", fgets(line, sizeof line, file) != NULL &&
                    ends_with(line, ": w1: No such file or directory\n"));
  check("warnx", fgets(line, sizeof line, file) != NULL &&
                     ends_with(line, ": x=1.5 n=123456789012\n"));
  check("errx", fgets(line, sizeof line, file) != NULL && ends_with(line, ": ex\n"));
  fclose(file);
  remove(name);
}

int main(void) {
  check("atexit", atexit(print_result) == 0);
  test_floats();
  test_stdio();
  test_scanf();
  test_fscanf();
  test_err();
  return failures != 0;
}
