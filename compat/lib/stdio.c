/* Functions the native <stdio.h> has only as macros, and small ISO additions. */

#include <stdio.h>
#include <unistd.h>

int (getc)(FILE *file) { return getc(file); }
int (putc)(int c, FILE *file) { return putc(c, file); }
int (feof)(FILE *file) { return feof(file); }
int (ferror)(FILE *file) { return ferror(file); }
int (fileno)(FILE *file) { return fileno(file); }

int fgetpos(FILE *file, fpos_t *position) {
  *position = ftell(file);
  return *position < 0 ? -1 : 0;
}

int fsetpos(FILE *file, const fpos_t *position) {
  return fseek(file, *position, SEEK_SET);
}

int remove(const char *path) { return unlink(path); }
