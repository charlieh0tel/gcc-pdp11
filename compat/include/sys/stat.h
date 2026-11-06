#ifndef _COMPAT_SYS_STAT_H_
#define _COMPAT_SYS_STAT_H_

#include <sys/types.h>
#include_next <sys/stat.h>

int chmod(const char *, mode_t);
int fchmod(int, mode_t);
int fstat(int, struct stat *);
int lstat(const char *, struct stat *);
int mkdir(const char *, mode_t);
int mkfifo(const char *, mode_t);
int mknod(const char *, mode_t, dev_t);
int stat(const char *, struct stat *);
mode_t umask(mode_t);

#endif
