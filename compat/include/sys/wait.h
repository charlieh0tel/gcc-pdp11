#ifndef _COMPAT_SYS_WAIT_H_
#define _COMPAT_SYS_WAIT_H_

#include <sys/types.h>
#include_next <sys/wait.h>

/* Native status macros take a union wait. These take the int POSIX uses. */
#undef WIFSTOPPED
#undef WIFSIGNALED
#undef WIFEXITED
#undef WEXITSTATUS
#undef WTERMSIG
#undef WSTOPSIG
#define WIFSTOPPED(status) (((status) & 0377) == 0177)
#define WIFSIGNALED(status) \
  (((status) & 0177) != 0 && ((status) & 0377) != 0177)
#define WIFEXITED(status) (((status) & 0177) == 0)
#define WEXITSTATUS(status) (((status) >> 8) & 0377)
#define WTERMSIG(status) ((status) & 0177)
#define WSTOPSIG(status) (((status) >> 8) & 0377)
#define WCOREDUMP(status) (((status) & 0200) != 0)
/* The kernel never reports that a stopped child continued. */
#define WIFCONTINUED(status) 0

pid_t wait(int *);
pid_t waitpid(pid_t, int *, int);
struct rusage;
pid_t wait3(int *, int, struct rusage *);

#endif
