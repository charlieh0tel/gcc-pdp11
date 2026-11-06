/* Native request macros have ('x'<<8), relying on K&R substitution inside a
   character constant. Under ISO C every request would get 'x'. */
#ifndef _COMPAT_SYS_IOCTL_H_
#define _COMPAT_SYS_IOCTL_H_

#include <sys/types.h>
#include_next <sys/ioctl.h>

#undef _IO
#undef _IOR
#undef _IOW
#undef _IOWR

/* The request groups native headers use. */
#define __IOC_GROUP_b 'b'
#define __IOC_GROUP_d 'd'
#define __IOC_GROUP_f 'f'
#define __IOC_GROUP_i 'i'
#define __IOC_GROUP_m 'm'
#define __IOC_GROUP_r 'r'
#define __IOC_GROUP_s 's'
#define __IOC_GROUP_t 't'
#define __IOC_GROUP_u 'u'
#define __IOC_GROUP_v 'v'
#define __IOC_GROUP_x 'x'

#define _IO(x, y) (IOC_VOID | (__IOC_GROUP_##x << 8) | (y))
#define _IOR(x, y, t) \
  (IOC_OUT | ((long)(sizeof(t) & IOCPARM_MASK) << 16) | (__IOC_GROUP_##x << 8) | (y))
#define _IOW(x, y, t) \
  (IOC_IN | ((long)(sizeof(t) & IOCPARM_MASK) << 16) | (__IOC_GROUP_##x << 8) | (y))
#define _IOWR(x, y, t)                                       \
  (IOC_INOUT | ((long)(sizeof(t) & IOCPARM_MASK) << 16) |    \
   (__IOC_GROUP_##x << 8) | (y))

int ioctl(int, long, ...);

#endif
