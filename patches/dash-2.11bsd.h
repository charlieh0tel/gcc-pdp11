/* Included before each dash source file, to fit its text in 64K.

   Shell arithmetic is long, not 64 bits. This removes libgcc 64-bit division and
   strtoll. getpwnam finds no user, so ~user does not expand, which removes ndbm and
   getpwent from the link. */
#include <inttypes.h>
#include <limits.h>
#include <pwd.h>
#include <stdint.h>
#include <stdlib.h>

#undef INTMAX_MAX
#undef INTMAX_MIN
#undef UINTMAX_MAX
#undef PRIdMAX
#define intmax_t long
#define uintmax_t unsigned long
#define INTMAX_MAX LONG_MAX
#define INTMAX_MIN LONG_MIN
#define UINTMAX_MAX ULONG_MAX
#define PRIdMAX "ld"
#define strtoimax strtol
#define strtoumax strtoul
#define getpwnam(name) ((struct passwd *)0)

/* The one qsort is of variable names. This links far less. */
static inline void __dash_sort_strings(char **items, size_t count,
                                       int (*compare)(const void *, const void *)) {
  for (size_t i = 1; i < count; i++) {
    char *const item = items[i];
    size_t j = i;
    for (; j > 0 && compare(&items[j - 1], &item) > 0; j--) items[j] = items[j - 1];
    items[j] = item;
  }
}
#define qsort(base, count, size, compare) \
  __dash_sort_strings((char **)(base), (count), (compare))
