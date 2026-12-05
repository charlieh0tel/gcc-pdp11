/* In place of native calloc, which does not check the product, and returns null
   for zero bytes. In a member of its own, because the check divides. */

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void *calloc(size_t count, size_t size) {
  if (size != 0 && count > SIZE_MAX / size) {
    errno = ENOMEM;
    return NULL;
  }
  void *const block = malloc(count * size);
  if (block != NULL) memset(block, 0, count * size);
  return block;
}
