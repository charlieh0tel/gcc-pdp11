/* In place of native <curses.h>, which has no prototypes and defines bool as
   char. libcurses.a uses char for bool, so the native structures and externs
   keep it, and bool and reg are restored after. Link with -lcurses -ltermcap.
   - delwin, idlok, mvcur, scroll, and touchwin return no value.
   - echo() and noecho() use the sgtty ECHO flag, which <termios.h> replaces.
   - The printw and scanw families are defined here over the compat printf and
     scanf: native ones use native __svfprintf. printw truncates to
     _COMPAT_CURSES_LINE - 1 characters; scanw reads with wgetstr, which has no
     length limit. */
#ifndef _COMPAT_CURSES_H_
#define _COMPAT_CURSES_H_

#include <stdarg.h>
#include <stdio.h>

/* Native K&R declarations; under C23, () declares no parameters. */
#define initscr __native_initscr
#define newwin __native_newwin
#define subwin __native_subwin
#define longname __native_longname
#define getcap __native_getcap
#pragma push_macro("bool")
#pragma push_macro("reg")
#undef bool
#undef reg
#include_next <curses.h>
#undef bool
#undef reg
#pragma pop_macro("reg")
#pragma pop_macro("bool")
#undef initscr
#undef newwin
#undef subwin
#undef longname
#undef getcap

/* The sgtty ECHO flag in sg_flags. */
#define _COMPAT_SGTTY_ECHO 0x0008
#undef echo
#undef noecho
#define echo() \
  (_tty.sg_flags |= _COMPAT_SGTTY_ECHO, _echoit = TRUE, stty(_tty_ch, &_tty))
#define noecho() \
  (_tty.sg_flags &= ~_COMPAT_SGTTY_ECHO, _echoit = FALSE, stty(_tty_ch, &_tty))

int box(WINDOW *, int, int);
void delwin(WINDOW *);
int endwin(void);
char *fullname(char *, char *);
char *getcap(const char *);
int gettmode(void);
void idlok(WINDOW *, int);
WINDOW *initscr(void);
char *longname(char *, char *);
void mvcur(int, int, int, int);
int mvwin(WINDOW *, int, int);
WINDOW *newwin(int, int, int, int);
int overlay(WINDOW *, WINDOW *);
int overwrite(WINDOW *, WINDOW *);
void scroll(WINDOW *);
int setterm(const char *);
WINDOW *subwin(WINDOW *, int, int, int, int);
int touchline(WINDOW *, int, int, int);
int touchoverlap(WINDOW *, WINDOW *);
void touchwin(WINDOW *);
void tstp(int);
int waddch(WINDOW *, int);
int waddstr(WINDOW *, const char *);
int wclear(WINDOW *);
int wclrtobot(WINDOW *);
int wclrtoeol(WINDOW *);
int wdelch(WINDOW *);
int wdeleteln(WINDOW *);
int werase(WINDOW *);
int wgetch(WINDOW *);
int wgetstr(WINDOW *, char *);
int winsch(WINDOW *, int);
int winsertln(WINDOW *);
int wmove(WINDOW *, int, int);
int wrefresh(WINDOW *);
char *wstandend(WINDOW *);
char *wstandout(WINDOW *);
int _putchar(int);
int gtty(int, struct sgttyb *);
int stty(int, struct sgttyb *);

/* libtermcap.a; there is no native <termcap.h>. */
extern short ospeed;
int tgetent(char *, const char *);
int tgetflag(const char *);
int tgetnum(const char *);
char *tgetstr(const char *, char **);
char *tgoto(const char *, int, int);
int tputs(const char *, int, int (*)(int));

/* The line buffer of printw and scanw. */
#define _COMPAT_CURSES_LINE 512

static inline int __compat_curses_print(WINDOW *window, const char *format,
                                        va_list args) {
  char text[_COMPAT_CURSES_LINE];
  if (vsnprintf(text, sizeof text, format, args) < 0) return ERR;
  return waddstr(window, text);
}

static inline int __compat_curses_scan(WINDOW *window, const char *format,
                                       va_list args) {
  char text[_COMPAT_CURSES_LINE];
  if (wgetstr(window, text) == ERR) return ERR;
  return vsscanf(text, format, args);
}

__attribute__((__format__(__printf__, 1, 2))) static inline int
printw(const char *format, ...) {
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_print(stdscr, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__printf__, 2, 3))) static inline int
wprintw(WINDOW *window, const char *format, ...) {
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_print(window, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__printf__, 3, 4))) static inline int
mvprintw(int y, int x, const char *format, ...) {
  if (wmove(stdscr, y, x) == ERR) return ERR;
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_print(stdscr, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__printf__, 4, 5))) static inline int
mvwprintw(WINDOW *window, int y, int x, const char *format, ...) {
  if (wmove(window, y, x) == ERR) return ERR;
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_print(window, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__scanf__, 1, 2))) static inline int
scanw(const char *format, ...) {
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_scan(stdscr, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__scanf__, 2, 3))) static inline int
wscanw(WINDOW *window, const char *format, ...) {
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_scan(window, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__scanf__, 3, 4))) static inline int
mvscanw(int y, int x, const char *format, ...) {
  if (wmove(stdscr, y, x) == ERR) return ERR;
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_scan(stdscr, format, args);
  va_end(args);
  return result;
}

__attribute__((__format__(__scanf__, 4, 5))) static inline int
mvwscanw(WINDOW *window, int y, int x, const char *format, ...) {
  if (wmove(window, y, x) == ERR) return ERR;
  va_list args;
  va_start(args, format);
  const int result = __compat_curses_scan(window, format, args);
  va_end(args);
  return result;
}

#endif
