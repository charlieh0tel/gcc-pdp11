/* Native free(NULL) sets the search pointer of malloc to the top of the stack,
   and native realloc(NULL, n) reads and may free there, after which malloc can
   return null for good. Native malloc(0) returns null, which programs take for
   failure. malloc.o defines all of them, so these wrap it and cannot replace it. */

#include <stdlib.h>

extern void *native_malloc(size_t) __asm__("_malloc");
extern void *native_realloc(void *, size_t) __asm__("_realloc");
extern void native_free(void *) __asm__("_free");

void *malloc(size_t size) { return native_malloc(size != 0 ? size : 1); }

void *realloc(void *pointer, size_t size) {
  if (pointer == NULL) return malloc(size);
  return native_realloc(pointer, size != 0 ? size : 1);
}

void free(void *pointer) {
  if (pointer != NULL) native_free(pointer);
}
