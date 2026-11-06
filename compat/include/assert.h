/* No include guard: ISO C has NDEBUG take effect at each inclusion. */
#undef assert
#ifdef NDEBUG
#define assert(ignore) ((void)0)
#else
[[noreturn]] void __compat_assert(const char *, int, const char *);
#define assert(expression) \
  ((expression) ? (void)0 : __compat_assert(__FILE__, __LINE__, #expression))
#endif
#ifndef static_assert
#define static_assert _Static_assert
#endif
