/* Functions native libc has only as macros, and small ISO additions. */

#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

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

/* Not unlink for a directory, which the superuser's unlink would remove with its
   entries still allocated. */
int remove(const char *path) {
  struct stat status;
  if (stat(path, &status) == 0 && S_ISDIR(status.st_mode)) return rmdir(path);
  return unlink(path);
}
