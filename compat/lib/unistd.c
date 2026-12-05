#include <sys/ioctl.h>
#include <sys/param.h>
#include <errno.h>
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
  if (size == 0) {
    errno = EINVAL;
    return NULL;
  }
  if (strlen(path) >= size) {
    errno = ERANGE;
    return NULL;
  }
  return strcpy(buffer, path);
}

extern void native_usleep(long) __asm__("_usleep");

int usleep(useconds_t microseconds) {
  native_usleep(microseconds);
  return 0;
}

extern pid_t native_getpgrp(pid_t) __asm__("_getpgrp");

pid_t getpgrp(void) { return native_getpgrp(0); }

extern int native_getgroups(int, gid_t *) __asm__("_getgroups");

int getgroups(int size, gid_t *list) {
  gid_t all[NGROUPS];
  if (size == 0) return native_getgroups(NGROUPS, all);
  return native_getgroups(size, list);
}

int setpgid(pid_t process, pid_t group) { return setpgrp(process, group); }

pid_t tcgetpgrp(int descriptor) {
  int group;
  return ioctl(descriptor, TIOCGPGRP, &group) < 0 ? -1 : group;
}

int tcsetpgrp(int descriptor, pid_t group) {
  int value = group;
  return ioctl(descriptor, TIOCSPGRP, &value);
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
      errno = EINVAL;
      return -1;
  }
}

int raise(int signal_number) { return kill(getpid(), signal_number); }
