/* The C locale, where each byte is one character. */

#include <ctype.h>
#include <errno.h>
#include <wchar.h>

enum { BYTE_LIMIT = 256, INCOMPLETE = -2, INVALID = -1 };

int mbsinit(const mbstate_t *state) {
  (void)state;
  return 1;
}

size_t mbrtowc(wchar_t *wide, const char *text, size_t size, mbstate_t *state) {
  (void)state;
  if (text == NULL) return 0;
  if (size == 0) return (size_t)INCOMPLETE;
  if (wide != NULL) *wide = (unsigned char)*text;
  return *text != '\0';
}

size_t mbrlen(const char *text, size_t size, mbstate_t *state) {
  return mbrtowc(NULL, text, size, state);
}

size_t wcrtomb(char *text, wchar_t wide, mbstate_t *state) {
  (void)state;
  if (text == NULL) return 1;
  if ((unsigned int)wide >= BYTE_LIMIT) {
    errno = EILSEQ;
    return (size_t)INVALID;
  }
  *text = wide;
  return 1;
}

size_t mbsrtowcs(wchar_t *target, const char **source, size_t size,
                 mbstate_t *state) {
  const char *text = *source;
  size_t count = 0;
  (void)state;
  for (; target == NULL || count < size; count++, text++) {
    if (target != NULL) target[count] = (unsigned char)*text;
    if (*text == '\0') {
      if (target != NULL) *source = NULL;
      return count;
    }
  }
  *source = text;
  return count;
}

wchar_t *wcschr(const wchar_t *text, wchar_t wide) {
  for (;; text++) {
    if (*text == wide) return (wchar_t *)text;
    if (*text == 0) return NULL;
  }
}

size_t wcslen(const wchar_t *text) {
  size_t length = 0;
  while (text[length] != 0) length++;
  return length;
}

int wcwidth(wchar_t wide) {
  if (wide == 0) return 0;
  return (unsigned int)wide < BYTE_LIMIT && isprint(wide) ? 1 : -1;
}
