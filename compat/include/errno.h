/* Native <errno.h> lacks EILSEQ, which ISO C requires, and EOVERFLOW, which POSIX
   requires. They map to EINVAL and ERANGE so that strerror has text for them. */
#ifndef _COMPAT_ERRNO_H_
#define _COMPAT_ERRNO_H_

#include_next <errno.h>

#define EILSEQ EINVAL
#define EOVERFLOW ERANGE

#endif
