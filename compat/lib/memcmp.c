/* Native memcmp compares signed bytes and stops at a count of 32768. ISO C
   compares unsigned char. */

#include <string.h>

int memcmp(const void *left, const void *right, size_t count) {
  const unsigned char *left_byte = left;
  const unsigned char *right_byte = right;
  for (; count > 0; count--, left_byte++, right_byte++) {
    if (*left_byte != *right_byte) return *left_byte - *right_byte;
  }
  return 0;
}
