/* Native <sys/times.h> needs time_t from a header it does not include. */
#ifndef _COMPAT_SYS_TIMES_H_
#define _COMPAT_SYS_TIMES_H_

#include <sys/types.h>
#include <time.h>
#include_next <sys/times.h>

/* Native times returns an int, 0 on success, and not elapsed ticks. */
int times(struct tms *);

#endif
