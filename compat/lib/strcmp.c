/* Native strcmp compares signed bytes. ISO C compares unsigned char. */

#include <string.h>

int strcmp(const char *left, const char *right) {
  const unsigned char *left_byte = (const unsigned char *)left;
  const unsigned char *right_byte = (const unsigned char *)right;
  while (*left_byte == *right_byte && *left_byte != '\0') {
    left_byte++;
    right_byte++;
  }
  return *left_byte - *right_byte;
}
