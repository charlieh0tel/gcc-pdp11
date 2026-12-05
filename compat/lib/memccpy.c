/* Native memccpy compares a sign-extended byte with the whole int, so 0251 never
   matches, and it stops at a count of 32768. */

#include <string.h>

void *memccpy(void *target, const void *source, int value, size_t count) {
  unsigned char *to = target;
  const unsigned char *from = source;
  for (; count > 0; count--) {
    if ((*to++ = *from++) == (unsigned char)value) return to;
  }
  return NULL;
}
