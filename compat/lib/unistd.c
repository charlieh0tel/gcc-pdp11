#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum {
  CLOCK_TICKS_PER_SECOND = 60,
};

char *getcwd(char *buffer, size_t size) {
  char path[PATH_MAX];
  if (getwd(path) == NULL) return NULL;
  if (buffer == NULL) return strdup(path);
  if (strlen(path) >= size) return NULL;
  return strcpy(buffer, path);
}

long sysconf(int name) {
  switch (name) {
    case _SC_CLK_TCK:
      return CLOCK_TICKS_PER_SECOND;
    case _SC_NPROCESSORS_ONLN:
      return 1;
    case _SC_OPEN_MAX:
      return OPEN_MAX;
    case _SC_PAGESIZE:
      return getpagesize();
    default:
      return -1;
  }
}

int raise(int signal_number) { return kill(getpid(), signal_number); }
