/* Native <sys/dir.h> under the POSIX names. Native closedir returns nothing;
   lib/dirent.c adapts it. */
#ifndef _COMPAT_DIRENT_H_
#define _COMPAT_DIRENT_H_

#include <sys/types.h>

#define opendir __native_opendir
#define readdir __native_readdir
#define telldir __native_telldir
#define seekdir __native_seekdir
#define closedir __native_closedir
#include <sys/dir.h>
#undef opendir
#undef readdir
#undef telldir
#undef seekdir
#undef closedir

#define dirent direct

#define closedir __compat_closedir

int closedir(DIR *);
DIR *opendir(const char *);
struct direct *readdir(DIR *);
long telldir(DIR *);
void seekdir(DIR *, long);

#endif
