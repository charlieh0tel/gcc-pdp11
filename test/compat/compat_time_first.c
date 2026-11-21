/* Compiled only, with -std=gnu99, which rejects a second identical struct.
   time.h and native sys/time.h must define struct timespec once. */

#include <time.h>
#include <sys/time.h>

struct timespec time_first;
