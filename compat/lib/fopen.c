/* Native fopen and freopen look for '+' only as the second character. */

#include <stdio.h>

extern FILE *native_fopen(const char *, const char *) __asm__("_fopen");
extern FILE *native_freopen(const char *, const char *, FILE *)
    __asm__("_freopen");
extern FILE *native_fdopen(int, const char *) __asm__("_fdopen");

enum { NATIVE_MODE_SIZE = 3 };

/* Copy mode without any 'b'. */
static const char *native_mode(const char *mode, char *copy) {
  int length = 0;
  for (; *mode != '\0' && length < NATIVE_MODE_SIZE - 1; mode++)
    if (*mode != 'b') copy[length++] = *mode;
  copy[length] = '\0';
  return copy;
}

FILE *fopen(const char *path, const char *mode) {
  char copy[NATIVE_MODE_SIZE];
  return native_fopen(path, native_mode(mode, copy));
}

FILE *freopen(const char *path, const char *mode, FILE *file) {
  char copy[NATIVE_MODE_SIZE];
  return native_freopen(path, native_mode(mode, copy), file);
}

FILE *fdopen(int descriptor, const char *mode) {
  char copy[NATIVE_MODE_SIZE];
  return native_fdopen(descriptor, native_mode(mode, copy));
}
