/* Native memset stops at a count of 32768. Native bzero takes the whole unsigned
   count. Under its own name, GCC would make the call to bzero a call to memset. */

#include <string.h>

extern void native_bzero(void *, size_t) __asm__("_bzero");

void *memset(void *block, int value, size_t count) {
  if (value == 0) {
    native_bzero(block, count);
    return block;
  }
  unsigned char *byte = block;
  for (; count > 0; count--) *byte++ = value;
  return block;
}
