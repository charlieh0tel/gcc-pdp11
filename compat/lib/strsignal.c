/* A member of its own, because the names are long. */

#include <signal.h>
#include <stdio.h>
#include <string.h>

extern char *sys_siglist[];

enum { UNKNOWN_SIZE = 24 };

char *strsignal(int number) {
  static char unknown[UNKNOWN_SIZE];
  if (number >= 0 && number < NSIG && sys_siglist[number] != NULL)
    return sys_siglist[number];
  sprintf(unknown, "Unknown signal %d", number);
  return unknown;
}
