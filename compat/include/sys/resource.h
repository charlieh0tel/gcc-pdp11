/* Native <sys/resource.h> has no rlim_t and no prototypes. */
#ifndef _COMPAT_SYS_RESOURCE_H_
#define _COMPAT_SYS_RESOURCE_H_

#include <sys/time.h>
#include <sys/types.h>
#include_next <sys/resource.h>

typedef long rlim_t;

int getrlimit(int, struct rlimit *);
int setrlimit(int, const struct rlimit *);
int getrusage(int, struct rusage *);

#endif
