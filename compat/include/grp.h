#ifndef _COMPAT_GRP_H_
#define _COMPAT_GRP_H_

#include <sys/types.h>

#define getgrent __native_getgrent
#define getgrgid __native_getgrgid
#define getgrnam __native_getgrnam
#include_next <grp.h>
#undef getgrent
#undef getgrgid
#undef getgrnam

struct group *getgrent(void);
struct group *getgrgid(gid_t);
struct group *getgrnam(const char *);

#endif
