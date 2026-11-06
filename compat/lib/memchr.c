/* Native memchr compares a sign-extended byte with the whole int, so 0251 never
   matches, and it stops at a count of 32768. ISO C converts to unsigned char. */

#include <string.h>

void *memchr(const void *block, int value, size_t count) {
  const unsigned char *byte = block;
  for (; count > 0; count--, byte++) {
    if (*byte == (unsigned char)value) return (void *)byte;
  }
  return NULL;
}
