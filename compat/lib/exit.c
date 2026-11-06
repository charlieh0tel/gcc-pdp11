/* Native libc has no atexit. */

#include <stdlib.h>
#include <unistd.h>

enum { MAX_HANDLERS = 32 };

/* Registered handlers, called last to first. */
static void (*handlers[MAX_HANDLERS])(void);
static int handler_count;

extern void _cleanup(void);

/* GCC calls __main from main. C programs have no constructors to run. */
void __main(void) {}

int atexit(void (*handler)(void)) {
  if (handler_count == MAX_HANDLERS) return -1;
  handlers[handler_count++] = handler;
  return 0;
}

void exit(int status) {
  while (handler_count > 0) handlers[--handler_count]();
  _cleanup();
  _exit(status);
}

void _Exit(int status) { _exit(status); }
