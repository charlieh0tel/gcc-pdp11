/* Wide character classes for the C locale only, where wide values above a byte
   belong to no class. */
#ifndef _COMPAT_WCTYPE_H_
#define _COMPAT_WCTYPE_H_

#include <ctype.h>
#include <wchar.h>

enum { __WCTYPE_BYTE_LIMIT = 256 };

#define __COMPAT_WIDE_CLASS(wide_name, byte_name)                  \
  static inline int wide_name(wint_t wide) {                       \
    return wide < __WCTYPE_BYTE_LIMIT && byte_name((int)wide);     \
  }

__COMPAT_WIDE_CLASS(iswalnum, isalnum)
__COMPAT_WIDE_CLASS(iswalpha, isalpha)
__COMPAT_WIDE_CLASS(iswblank, isblank)
__COMPAT_WIDE_CLASS(iswcntrl, iscntrl)
__COMPAT_WIDE_CLASS(iswdigit, isdigit)
__COMPAT_WIDE_CLASS(iswgraph, isgraph)
__COMPAT_WIDE_CLASS(iswlower, islower)
__COMPAT_WIDE_CLASS(iswprint, isprint)
__COMPAT_WIDE_CLASS(iswpunct, ispunct)
__COMPAT_WIDE_CLASS(iswspace, isspace)
__COMPAT_WIDE_CLASS(iswupper, isupper)
__COMPAT_WIDE_CLASS(iswxdigit, isxdigit)

#undef __COMPAT_WIDE_CLASS

/* An index into the class table in lib/wctype.c, or 0 for no such class. */
typedef int wctype_t;

wctype_t wctype(const char *);
int iswctype(wint_t, wctype_t);

static inline wint_t towlower(wint_t wide) {
  return wide < __WCTYPE_BYTE_LIMIT ? (wint_t)tolower((int)wide) : wide;
}

static inline wint_t towupper(wint_t wide) {
  return wide < __WCTYPE_BYTE_LIMIT ? (wint_t)toupper((int)wide) : wide;
}

#endif
