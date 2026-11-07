/* Compiled only. Native sys/param.h includes sys/stddef.h, whose guard must not stop
   GCC's stddef.h from defining size_t for later headers. */

#include <sys/param.h>
#include <stdio.h>

static_assert(sizeof(size_t) == 2, "size_t after sys/param.h");
