#ifndef _COMPAT_FCNTL_H_
#define _COMPAT_FCNTL_H_

/* The native header declares open with a char * path. */
#define open __native_open
#include_next <fcntl.h>
#undef open

int open(const char *, int, ...);

#endif
