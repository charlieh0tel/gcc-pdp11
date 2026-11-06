/* Native libc has only atof, which does not report where it stopped. */

#include <ctype.h>
#include <stdlib.h>

double strtod(const char *text, char **end) {
  const char *p = text;
  int any = 0;
  while (isspace((unsigned char)*p)) p++;
  if (*p == '-' || *p == '+') p++;
  for (; isdigit((unsigned char)*p); p++) any = 1;
  if (*p == '.') {
    p++;
    for (; isdigit((unsigned char)*p); p++) any = 1;
  }
  if (!any) {
    if (end != NULL) *end = (char *)text;
    return 0;
  }
  if (*p == 'e' || *p == 'E') {
    const char *q = p + 1;
    if (*q == '-' || *q == '+') q++;
    if (isdigit((unsigned char)*q)) {
      while (isdigit((unsigned char)*q)) q++;
      p = q;
    }
  }
  if (end != NULL) *end = (char *)p;
  return atof(text);
}
