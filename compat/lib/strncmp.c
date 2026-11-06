/* Native strncmp compares signed bytes. ISO C compares unsigned char. */

#include <string.h>

int strncmp(const char *left, const char *right, size_t count) {
  const unsigned char *left_byte = (const unsigned char *)left;
  const unsigned char *right_byte = (const unsigned char *)right;
  for (; count > 0; count--, left_byte++, right_byte++) {
    if (*left_byte != *right_byte) return *left_byte - *right_byte;
    if (*left_byte == '\0') break;
  }
  return 0;
}
