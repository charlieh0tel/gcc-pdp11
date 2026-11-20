#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern void native_unsetenv(const char *) __asm__("_unsetenv");

int unsetenv(const char *name) {
  if (name == NULL || *name == '\0' || strchr(name, '=') != NULL) {
    errno = EINVAL;
    return -1;
  }
  native_unsetenv(name);
  return 0;
}

/* Native setenv copies, so a later change to the string is not seen. */
int putenv(char *assignment) {
  char *const equals = strchr(assignment, '=');
  if (equals == NULL) {
    unsetenv(assignment);
    return 0;
  }
  *equals = '\0';
  const int result = setenv(assignment, equals + 1, 1);
  *equals = '=';
  return result;
}
