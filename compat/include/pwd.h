#ifndef _COMPAT_PWD_H_
#define _COMPAT_PWD_H_

#include <sys/types.h>

#define getpwent __native_getpwent
#define getpwuid __native_getpwuid
#define getpwnam __native_getpwnam
#define endpwent __native_endpwent
#define setpwfile __native_setpwfile
#define setpassent __native_setpassent
#define setpwent __native_setpwent
#include_next <pwd.h>
#undef getpwent
#undef getpwuid
#undef getpwnam
#undef endpwent
#undef setpwfile
#undef setpassent
#undef setpwent

void endpwent(void);
struct passwd *getpwent(void);
struct passwd *getpwnam(const char *);
struct passwd *getpwuid(uid_t);
int setpassent(int);
int setpwent(void);
void setpwfile(const char *);

#endif
