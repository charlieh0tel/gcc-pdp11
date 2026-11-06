/* Native <sys/dir.h> under the POSIX names. Native closedir returns nothing. */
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

void __compat_closedir(DIR *) __asm__("_closedir");
#define closedir(dir) (__compat_closedir(dir), 0)

DIR *opendir(const char *);
struct direct *readdir(DIR *);
long telldir(DIR *);
void seekdir(DIR *, long);

#endif
