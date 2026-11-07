/* Wide characters for the C locale only, where each byte is one character. */
#ifndef _COMPAT_WCHAR_H_
#define _COMPAT_WCHAR_H_

#include <stddef.h>
#define __need_wint_t
#include <stddef.h>

#define WEOF ((wint_t)-1)

/* Conversion state. The C locale has none, and this keeps the type complete. */
typedef struct {
  char unused;
} mbstate_t;

int mbsinit(const mbstate_t *);
size_t mbrlen(const char *, size_t, mbstate_t *);
size_t mbrtowc(wchar_t *, const char *, size_t, mbstate_t *);
size_t wcrtomb(char *, wchar_t, mbstate_t *);
size_t mbsrtowcs(wchar_t *, const char **, size_t, mbstate_t *);
wchar_t *wcschr(const wchar_t *, wchar_t);
size_t wcslen(const wchar_t *);
int wcwidth(wchar_t);

#endif
