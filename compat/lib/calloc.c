/* Native calloc does not check the product, and returns null for zero bytes. In a
   member of its own, because the check divides. */

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

extern void *native_calloc(size_t, size_t) __asm__("_calloc");

void *calloc(size_t count, size_t size) {
  if (count == 0 || size == 0) return native_calloc(1, 1);
  if (count > SIZE_MAX / size) {
    errno = ENOMEM;
    return NULL;
  }
  return native_calloc(count, size);
}
