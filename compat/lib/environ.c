/* The environment functions that change environ. Native putenv is missing, and
   native setenv copies, so putenv on top of it did not keep the caller's string
   as POSIX requires. Native unsetenv returns nothing. These replace setenv.o,
   which defines both setenv and unsetenv. Native getenv reads environ. */

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* environ when this file allocated it, so that it can be freed when it grows.
   Entries that setenv allocated are not freed: putenv may have replaced them, or
   a caller may still hold one from getenv. */
static char **owned;

static int valid_name(const char *name) {
  return name != NULL && *name != '\0' && strchr(name, '=') == NULL;
}

/* The index of the entry for the length bytes at name, or -1. */
static int find(const char *name, size_t length) {
  for (int i = 0; environ[i] != NULL; i++) {
    if (strncmp(environ[i], name, length) == 0 && environ[i][length] == '=')
      return i;
  }
  return -1;
}

/* Set the entry for the name that is the first length bytes of entry. */
static int store(char *entry, size_t length) {
  const int index = find(entry, length);
  if (index >= 0) {
    environ[index] = entry;
    return 0;
  }
  size_t count = 0;
  while (environ[count] != NULL) count++;
  /* Not realloc: native realloc frees the block when it fails. */
  char **const grown = malloc((count + 2) * sizeof *grown);
  if (grown == NULL) {
    errno = ENOMEM;
    return -1;
  }
  memcpy(grown, environ, count * sizeof *grown);
  grown[count] = entry;
  grown[count + 1] = NULL;
  if (environ == owned) free(owned);
  environ = owned = grown;
  return 0;
}

int putenv(char *assignment) {
  const char *const equals = strchr(assignment, '=');
  if (equals == NULL) return unsetenv(assignment);
  return store(assignment, equals - assignment);
}

int setenv(const char *name, const char *value, int overwrite) {
  if (!valid_name(name)) {
    errno = EINVAL;
    return -1;
  }
  const size_t length = strlen(name);
  if (!overwrite && find(name, length) >= 0) return 0;
  char *const entry = malloc(length + strlen(value) + 2);
  if (entry == NULL) {
    errno = ENOMEM;
    return -1;
  }
  memcpy(entry, name, length);
  entry[length] = '=';
  strcpy(entry + length + 1, value);
  if (store(entry, length) < 0) {
    free(entry);
    return -1;
  }
  return 0;
}

int unsetenv(const char *name) {
  if (!valid_name(name)) {
    errno = EINVAL;
    return -1;
  }
  const size_t length = strlen(name);
  int index;
  while ((index = find(name, length)) >= 0) {
    for (; environ[index] != NULL; index++) environ[index] = environ[index + 1];
  }
  return 0;
}
