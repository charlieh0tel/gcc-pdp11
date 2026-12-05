/* Native memcpy stops at a count of 32768. Native bcopy takes the whole unsigned
   count. Under its own name, GCC would make the call to bcopy a call to memmove. */

#include <string.h>

extern void native_bcopy(const void *, void *, size_t) __asm__("_bcopy");

void *memcpy(void *target, const void *source, size_t count) {
  native_bcopy(source, target, count);
  return target;
}
