/* Native <errno.h> lacks EILSEQ, which ISO C requires. It maps to EINVAL so that
   strerror has text for it. */
#ifndef _COMPAT_ERRNO_H_
#define _COMPAT_ERRNO_H_

#include_next <errno.h>

#define EILSEQ EINVAL

#endif
