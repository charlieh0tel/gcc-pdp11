/* Compiled only. Native sys/param.h includes sys/stddef.h, whose guard must not stop
   GCC's stddef.h from defining size_t for later headers. Its machine/limits.h
   also redefines the limits.h names, which must keep their ISO C values and types. */

#include <limits.h>
#include <sys/param.h>
#include <stdio.h>

static_assert(sizeof(size_t) == 2, "size_t after sys/param.h");
static_assert(CHAR_MIN == -128 && CHAR_MAX == 127, "CHAR_MIN");
static_assert(SCHAR_MIN == -128 && SCHAR_MAX == 127, "SCHAR_MIN");
static_assert(UCHAR_MAX == 255, "UCHAR_MAX");
static_assert(SHRT_MIN == -32768 && SHRT_MAX == 32767, "SHRT_MIN");
static_assert(INT_MIN == -32768 && INT_MAX == 32767, "INT_MIN");
static_assert(UINT_MAX == 65535U, "UINT_MAX");
static_assert(LONG_MIN == -2147483647L - 1 && LONG_MAX == 2147483647L, "LONG_MIN");
static_assert(ULONG_MAX == 4294967295UL, "ULONG_MAX");
static_assert(_Generic(INT_MIN, int: 1, default: 0), "INT_MIN is int");
static_assert(_Generic(LONG_MIN, long: 1, default: 0), "LONG_MIN is long");
static_assert(_Generic(UINT_MAX, unsigned: 1, default: 0), "UINT_MAX is unsigned");
static_assert(_Generic(SHRT_MIN, int: 1, default: 0), "SHRT_MIN is int");
static_assert(_Generic(USHRT_MAX, unsigned: 1, default: 0), "USHRT_MAX is unsigned");
