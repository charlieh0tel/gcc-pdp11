/* The allocator, in place of native malloc.o, which defines malloc, free, and
   realloc. Native free(NULL) and realloc(NULL, n) corrupt its arena, malloc(0)
   returns null, the size rounding wraps for sizes near 65535, and realloc frees
   the block before it allocates, so a failed realloc loses it. With these three
   in one member, a link gets either all of these or all of native malloc.o, and
   native libc members call the same allocator as the program.

   A first fit free list in address order, as in K&R: each block starts with a
   header, and sizes count headers. */

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* The header of a block. On the free list, next is the next free block, in
   address order, and the list is circular through base. */
union header {
  struct {
    union header *next;
    size_t units;
  } block;
  /* The strictest alignment: a word. */
  int align;
};

enum {
  UNIT = sizeof(union header),
  /* The least that more_core asks for, in units. */
  MIN_CORE = 256,
};

static union header base;
static union header *free_list;

static void release(union header *block);

/* The units for size bytes and a header, or 0 if past what size_t can count. */
static size_t units_for(size_t size) {
  if (size > SIZE_MAX - 2 * UNIT) return 0;
  return (size + UNIT - 1) / UNIT + 1;
}

/* Extend the break by units, and add the memory to the free list. */
static int more_core(size_t units) {
  char *const start = sbrk(0);
  if (start == (char *)-1) return 0;
  /* The break starts after the data, which may end on an odd byte. */
  const size_t pad = (uintptr_t)start & 1;
  const size_t bytes = units * UNIT;
  if (bytes / UNIT != units || bytes > SIZE_MAX - pad ||
      (uintptr_t)start > UINTPTR_MAX - pad - bytes)
    return 0;
  if (brk(start + pad + bytes) < 0) return 0;
  union header *const block = (union header *)(start + pad);
  block->block.units = units;
  release(block);
  return 1;
}

void *malloc(size_t size) {
  const size_t units = units_for(size);
  if (units == 0) {
    errno = ENOMEM;
    return NULL;
  }
  if (free_list == NULL) {
    base.block.next = free_list = &base;
    base.block.units = 0;
  }
  for (union header *previous = free_list, *block = previous->block.next;;
       previous = block, block = block->block.next) {
    if (block->block.units >= units) {
      if (block->block.units == units) {
        previous->block.next = block->block.next;
      } else {
        block->block.units -= units;
        block += block->block.units;
        block->block.units = units;
      }
      free_list = previous;
      return block + 1;
    }
    if (block == free_list) {
      if (!more_core(units > MIN_CORE ? units : MIN_CORE) && !more_core(units)) {
        errno = ENOMEM;
        return NULL;
      }
      /* release moved free_list to the new memory, or the block before it. */
      block = free_list;
    }
  }
}

/* Put block on the free list, joined to the free blocks next to it. */
static void release(union header *block) {
  union header *at = free_list;
  while (!(block > at && block < at->block.next)) {
    /* At the end of the list, block may go after the last or before the first. */
    if (at >= at->block.next && (block > at || block < at->block.next)) break;
    at = at->block.next;
  }
  if (block + block->block.units == at->block.next) {
    block->block.units += at->block.next->block.units;
    block->block.next = at->block.next->block.next;
  } else {
    block->block.next = at->block.next;
  }
  if (at + at->block.units == block) {
    at->block.units += block->block.units;
    at->block.next = block->block.next;
  } else {
    at->block.next = block;
  }
  free_list = at;
}

void free(void *pointer) {
  if (pointer != NULL) release((union header *)pointer - 1);
}

void *realloc(void *pointer, size_t size) {
  if (pointer == NULL) return malloc(size);
  const size_t units = units_for(size);
  if (units == 0) {
    errno = ENOMEM;
    return NULL;
  }
  union header *const block = (union header *)pointer - 1;
  const size_t had = block->block.units;
  if (had >= units) {
    /* Free the tail if it can hold a header and some data. */
    if (had - units >= 2) {
      union header *const tail = block + units;
      tail->block.units = had - units;
      block->block.units = units;
      release(tail);
    }
    return pointer;
  }
  void *const moved = malloc(size);
  if (moved == NULL) return NULL;
  memcpy(moved, pointer, (had - 1) * UNIT);
  free(pointer);
  return moved;
}
