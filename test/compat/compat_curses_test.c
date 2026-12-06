/* Checks compat curses.h with native libcurses.a and libtermcap.a, without a
   terminal: windows are written and read in memory, and scanw reads a file on
   standard input. termios.h comes first, so that ECHO has the POSIX value. */

#include <termios.h>

#include <curses.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "check.h"

/* The sgtty TANDEM flag, which is POSIX ECHO. */
#define SGTTY_TANDEM 0x0001

/* Whether row y of window from column x starts with text. */
static bool row_has(WINDOW *window, int y, int x, const char *text) {
  for (int i = 0; text[i] != '\0'; i++) {
    if ((window->_y[y][x + i] & 0177) != text[i]) return false;
  }
  return true;
}

static void test_echo(void) {
  static const char name[] = "cmpcur.tty";
  const int descriptor = open(name, O_CREAT | O_RDWR | O_TRUNC, 0644);
  check("open tty file", descriptor >= 0);
  /* stty on a plain file fails and leaves the terminal alone. */
  _tty_ch = descriptor;
  _tty.sg_flags = _COMPAT_SGTTY_ECHO | SGTTY_TANDEM;
  noecho();
  check("noecho clears sgtty ECHO", !(_tty.sg_flags & _COMPAT_SGTTY_ECHO));
  check("noecho keeps TANDEM", _tty.sg_flags & SGTTY_TANDEM);
  check("noecho _echoit", !_echoit);
  echo();
  check("echo sets sgtty ECHO", _tty.sg_flags & _COMPAT_SGTTY_ECHO);
  check("echo _echoit", _echoit);
  close(descriptor);
  unlink(name);
}

static void test_windows(void) {
  LINES = 24;
  COLS = 80;
  WINDOW *window = newwin(5, 40, 0, 0);
  if (window == NULL) {
    fail("newwin", "NULL");
    return;
  }
  check("mvwprintw", mvwprintw(window, 1, 2, "%lld|%.2f|%s", 12345678901LL, 2.5,
                               "end") == OK);
  check("mvwprintw text", row_has(window, 1, 2, "12345678901|2.50|end"));
  check("wprintw", wprintw(window, "+%d", -7) == OK);
  check("wprintw text", row_has(window, 1, 22, "+-7"));
  check("waddch", mvwaddch(window, 2, 0, 'x') == OK && row_has(window, 2, 0, "x"));
  delwin(window);

  WINDOW *boxed = newwin(3, 4, 0, 0);
  if (boxed == NULL) {
    fail("newwin box", "NULL");
    return;
  }
  box(boxed, '|', '-');
  check("box top", row_has(boxed, 0, 1, "--"));
  check("box side", row_has(boxed, 1, 0, "|") && row_has(boxed, 1, 3, "|"));
  delwin(boxed);
}

static void test_scanw(void) {
  static const char name[] = "cmpcur.in";
  static const char input[] = "42 12345678901\nskip\n";
  const int descriptor = open(name, O_CREAT | O_RDWR | O_TRUNC, 0644);
  check("open input", descriptor >= 0);
  check("write input",
        write(descriptor, input, sizeof input - 1) == (ssize_t)(sizeof input - 1));
  lseek(descriptor, 0, SEEK_SET);
  check("dup2 input", dup2(descriptor, STDIN_FILENO) == STDIN_FILENO);
  close(descriptor);
  WINDOW *window = newwin(2, 20, 0, 0);
  if (window == NULL) {
    fail("newwin scanw", "NULL");
    return;
  }
  /* Echo writes to curscr, which needs initscr. */
  _echoit = FALSE;
  int small = 0;
  long long large = 0;
  check("mvwscanw count", mvwscanw(window, 0, 0, "%d %lld", &small, &large) == 2);
  check("mvwscanw values", small == 42 && large == 12345678901LL);
  delwin(window);
  unlink(name);
}

static void test_termcap(void) {
  check("tgoto", strcmp(tgoto("\033[%i%d;%dH", 4, 9), "\033[10;5H") == 0);
}

int main(void) {
  check("atexit", atexit(print_result) == 0);
  test_echo();
  test_windows();
  test_scanw();
  test_termcap();
  return failures != 0;
}
