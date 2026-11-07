/* POSIX terminal calls over the 4.3BSD driver.

   The driver has one mode word, so the mapping is:
   - RAW: neither ICANON nor ISIG. No input or output processing.
   - CBREAK: ICANON off with ISIG on.
   - CRMOD: ICRNL or ONLCR, which the driver cannot separate. It is ignored in RAW.
   - ECHO: ECHO.
   Other flags have no driver equivalent. VMIN and VTIME are stored only. */

#include <sys/ioctl.h>

/* The sgtty flag. termios.h replaces this name with the POSIX flag. */
enum { DRIVER_ECHO = ECHO };

#include <termios.h>

/* VMIN and VTIME as last set, since the driver does not hold them. */
static cc_t saved_min = 1;
static cc_t saved_time;

int tcgetattr(int descriptor, struct termios *terminal) {
  struct sgttyb mode;
  struct tchars characters;
  if (ioctl(descriptor, TIOCGETP, &mode) < 0) return -1;
  if (ioctl(descriptor, TIOCGETC, &characters) < 0) return -1;

  terminal->c_iflag = IXON;
  terminal->c_oflag = 0;
  terminal->c_cflag = CS8 | CREAD;
  terminal->c_lflag = IEXTEN;
  if (mode.sg_flags & RAW) {
    terminal->c_iflag = 0;
  } else {
    terminal->c_oflag |= OPOST;
    terminal->c_lflag |= ISIG;
    if (!(mode.sg_flags & CBREAK)) terminal->c_lflag |= ICANON;
    if (mode.sg_flags & CRMOD) {
      terminal->c_iflag |= ICRNL;
      terminal->c_oflag |= ONLCR;
    }
  }
  if (mode.sg_flags & DRIVER_ECHO) terminal->c_lflag |= ECHO;

  terminal->c_cc[VERASE] = mode.sg_erase;
  terminal->c_cc[VKILL] = mode.sg_kill;
  terminal->c_cc[VINTR] = characters.t_intrc;
  terminal->c_cc[VQUIT] = characters.t_quitc;
  terminal->c_cc[VSTART] = characters.t_startc;
  terminal->c_cc[VSTOP] = characters.t_stopc;
  terminal->c_cc[VEOF] = characters.t_eofc;
  terminal->c_cc[VEOL] = characters.t_brkc;
  terminal->c_cc[VSUSP] = 0;
  terminal->c_cc[VMIN] = saved_min;
  terminal->c_cc[VTIME] = saved_time;
  terminal->c_ispeed = mode.sg_ispeed;
  terminal->c_ospeed = mode.sg_ospeed;
  return 0;
}

int tcsetattr(int descriptor, int action, const struct termios *terminal) {
  struct sgttyb mode;
  struct tchars characters;
  if (ioctl(descriptor, TIOCGETP, &mode) < 0) return -1;

  mode.sg_flags &= ~(RAW | CBREAK | CRMOD | DRIVER_ECHO);
  if (!(terminal->c_lflag & (ICANON | ISIG)))
    mode.sg_flags |= RAW;
  else if (!(terminal->c_lflag & ICANON))
    mode.sg_flags |= CBREAK;
  if ((terminal->c_iflag & ICRNL) ||
      ((terminal->c_oflag & OPOST) && (terminal->c_oflag & ONLCR)))
    mode.sg_flags |= CRMOD;
  if (terminal->c_lflag & ECHO) mode.sg_flags |= DRIVER_ECHO;

  mode.sg_erase = terminal->c_cc[VERASE];
  mode.sg_kill = terminal->c_cc[VKILL];
  mode.sg_ispeed = terminal->c_ispeed;
  mode.sg_ospeed = terminal->c_ospeed;

  characters.t_intrc = terminal->c_cc[VINTR];
  characters.t_quitc = terminal->c_cc[VQUIT];
  characters.t_startc = terminal->c_cc[VSTART];
  characters.t_stopc = terminal->c_cc[VSTOP];
  characters.t_eofc = terminal->c_cc[VEOF];
  characters.t_brkc = terminal->c_cc[VEOL];
  if (ioctl(descriptor, TIOCSETC, &characters) < 0) return -1;
  if (ioctl(descriptor, action == TCSAFLUSH ? TIOCSETP : TIOCSETN, &mode) < 0)
    return -1;

  saved_min = terminal->c_cc[VMIN];
  saved_time = terminal->c_cc[VTIME];
  return 0;
}

void cfmakeraw(struct termios *terminal) {
  terminal->c_iflag &= ~(BRKINT | ICRNL | IGNBRK | IGNCR | INLCR | ISTRIP | IXON |
                         PARMRK);
  terminal->c_oflag &= ~OPOST;
  terminal->c_lflag &= ~(ECHO | ECHONL | ICANON | IEXTEN | ISIG);
  terminal->c_cflag = (terminal->c_cflag & ~(CSIZE | PARENB)) | CS8;
  terminal->c_cc[VMIN] = 1;
  terminal->c_cc[VTIME] = 0;
}

speed_t cfgetispeed(const struct termios *terminal) {
  return terminal->c_ispeed;
}

speed_t cfgetospeed(const struct termios *terminal) {
  return terminal->c_ospeed;
}

int cfsetispeed(struct termios *terminal, speed_t speed) {
  terminal->c_ispeed = speed;
  return 0;
}

int cfsetospeed(struct termios *terminal, speed_t speed) {
  terminal->c_ospeed = speed;
  return 0;
}
