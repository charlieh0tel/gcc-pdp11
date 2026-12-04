/* The native header does not declare ioctl. */
#ifndef _COMPAT_SYS_IOCTL_H_
#define _COMPAT_SYS_IOCTL_H_

#include <sys/types.h>
#include_next <sys/ioctl.h>

int ioctl(int, long, ...);

#endif
