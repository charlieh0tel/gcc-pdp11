/* Named character classes for the C locale. In a member of their own, because the
   table links every class function. */

#include <string.h>
#include <wctype.h>

/* One named class. An entry's index plus 1 is its wctype_t. */
struct wide_class {
  const char *name;
  int (*test)(int);
};

static const struct wide_class classes[] = {
    {"alnum", isalnum}, {"alpha", isalpha}, {"blank", isblank}, {"cntrl", iscntrl},
    {"digit", isdigit}, {"graph", isgraph}, {"lower", islower}, {"print", isprint},
    {"punct", ispunct}, {"space", isspace}, {"upper", isupper}, {"xdigit", isxdigit},
};

enum { CLASS_COUNT = sizeof classes / sizeof classes[0] };

wctype_t wctype(const char *name) {
  for (int i = 0; i < CLASS_COUNT; i++)
    if (strcmp(name, classes[i].name) == 0) return i + 1;
  return 0;
}

int iswctype(wint_t wide, wctype_t type) {
  if (type <= 0 || type > CLASS_COUNT || wide >= __WCTYPE_BYTE_LIMIT) return 0;
  return classes[type - 1].test((int)wide);
}
