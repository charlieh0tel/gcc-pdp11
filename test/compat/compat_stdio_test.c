/* Checks the compat stdio functions, apart from compat_test.c so that
   each program fits 64K at -O0. */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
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

int main(void) {
  check("atexit", atexit(print_result) == 0);
  test_stdio();
  return failures != 0;
}
