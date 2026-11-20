#ifndef _COMPAT_STDLIB_H_
#define _COMPAT_STDLIB_H_

#include <stddef.h>

#define EXIT_FAILURE 1
#define EXIT_SUCCESS 0
#define RAND_MAX 0x7fff
#define MB_CUR_MAX 1
#define alloca(size) __builtin_alloca(size)

typedef struct {
  int quot;
  int rem;
} div_t;

typedef struct {
  long quot;
  long rem;
} ldiv_t;

typedef struct {
  long long quot;
  long long rem;
} lldiv_t;

[[noreturn]] void abort(void);
[[noreturn]] void exit(int);
[[noreturn]] void _Exit(int);
int atexit(void (*)(void));
int abs(int);
long labs(long);
long long llabs(long long);
div_t div(int, int);
ldiv_t ldiv(long, long);
lldiv_t lldiv(long long, long long);
double atof(const char *);
int atoi(const char *);
long atol(const char *);
long long atoll(const char *);
double strtod(const char *, char **);
long strtol(const char *, char **, int);
unsigned long strtoul(const char *, char **, int);
long long strtoll(const char *, char **, int);
unsigned long long strtoull(const char *, char **, int);
/* Native free(NULL) and realloc(NULL, n) corrupt the allocator. See lib/alloc.c. */
#define malloc __compat_malloc
#define calloc __compat_calloc
#define realloc __compat_realloc
#define free __compat_free
/* Native free(NULL) and realloc(NULL, n) corrupt the allocator. See lib/alloc.c. */
#define malloc __compat_malloc
#define calloc __compat_calloc
#define realloc __compat_realloc
#define free __compat_free
void *malloc(size_t);
void *calloc(size_t, size_t);
void *realloc(void *, size_t);
void *reallocarray(void *, size_t, size_t);
void free(void *);
char *getenv(const char *);
int putenv(char *);
int setenv(const char *, const char *, int);
/* Native unsetenv returns nothing. POSIX returns 0 or -1. */
#define unsetenv __compat_unsetenv
int unsetenv(const char *);
int system(const char *);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
void *bsearch(const void *, const void *, size_t, size_t,
              int (*)(const void *, const void *));
int rand(void);
void srand(unsigned int);
long random(void);
void srandom(unsigned int);
char *mktemp(char *);
int mkstemp(char *);
int daemon(int, int);

#endif
