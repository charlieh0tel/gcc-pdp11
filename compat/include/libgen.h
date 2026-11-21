#ifndef _COMPAT_LIBGEN_H_
#define _COMPAT_LIBGEN_H_

/* Both may change the string they are given, as POSIX allows. */
char *basename(char *);
char *dirname(char *);

#endif
