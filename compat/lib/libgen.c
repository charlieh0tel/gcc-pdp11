#include <libgen.h>
#include <string.h>

static char dot[] = ".";
static char slash[] = "/";

/* Cuts trailing slashes after the first character. Returns the new length. */
static size_t trim_slashes(char *path) {
  size_t length = strlen(path);
  while (length > 1 && path[length - 1] == '/') path[--length] = '\0';
  return length;
}

char *basename(char *path) {
  if (path == NULL || *path == '\0') return dot;
  trim_slashes(path);
  if (strcmp(path, "/") == 0) return slash;
  char *last = strrchr(path, '/');
  return last == NULL ? path : last + 1;
}

char *dirname(char *path) {
  if (path == NULL || *path == '\0') return dot;
  size_t length = trim_slashes(path);
  while (length > 0 && path[length - 1] != '/') length--;
  if (length == 0) return dot;
  while (length > 1 && path[length - 1] == '/') length--;
  path[length] = '\0';
  return path;
}
