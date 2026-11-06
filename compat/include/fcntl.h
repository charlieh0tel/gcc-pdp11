#ifndef _COMPAT_FCNTL_H_
#define _COMPAT_FCNTL_H_

#include_next <fcntl.h>

int creat(const char *, mode_t);
int fcntl(int, int, ...);
int flock(int, int);
int open(const char *, int, ...);

#endif
