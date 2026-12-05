/* ISO and POSIX additions over the native stdio. */
#ifndef _COMPAT_STDIO_H_
#define _COMPAT_STDIO_H_

#include <stdarg.h>
#include <sys/types.h>

#include_next <stdio.h>

/* The native header defines NULL as 0. */
#undef NULL
#define __need_NULL
#include <stddef.h>

/* The native header maps vfprintf and vfscanf to libc's __svfprintf and
   __svfscanf. libcompat has its own printf and scanf families, with long long
   and the C99 conversions. */
#undef vfprintf
#undef vfscanf

int scanf(const char *, ...) __attribute__((format(scanf, 1, 2)));
int fscanf(FILE *, const char *, ...) __attribute__((format(scanf, 2, 3)));
int sscanf(const char *, const char *, ...)
    __attribute__((format(scanf, 2, 3)));
int printf(const char *, ...) __attribute__((format(printf, 1, 2)));
int fprintf(FILE *, const char *, ...) __attribute__((format(printf, 2, 3)));
int sprintf(char *, const char *, ...) __attribute__((format(printf, 2, 3)));
int snprintf(char *, size_t, const char *, ...)
    __attribute__((format(printf, 3, 4)));
int asprintf(char **, const char *, ...) __attribute__((format(printf, 2, 3)));
int vfprintf(FILE *, const char *, va_list);
int vfscanf(FILE *, const char *, va_list)
    __attribute__((format(scanf, 2, 0)));
int vscanf(const char *, va_list) __attribute__((format(scanf, 1, 0)));
int vsscanf(const char *, const char *, va_list)
    __attribute__((format(scanf, 2, 0)));
int vasprintf(char **, const char *, va_list);
ssize_t getdelim(char **, size_t *, int, FILE *);
ssize_t getline(char **, size_t *, FILE *);

#endif
