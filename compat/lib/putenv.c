#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
