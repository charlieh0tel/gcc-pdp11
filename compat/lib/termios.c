/* POSIX terminal calls over the 4.3BSD driver, as 4.4BSD tty_compat.c maps them.

   The sgtty mode word (TIOCGETP, TIOCSETP, TIOCSETN):
   - RAW: neither ICANON nor ISIG. No input or output processing.
   - CBREAK: ICANON off with ISIG on.
   - CRMOD: ICRNL or ONLCR, which the driver cannot separate. It is ignored in RAW.
   - ECHO: ECHO. TANDEM: IXOFF. XTABS: OXTABS.
   The local mode word (TIOCLGET, TIOCLSET):
   - LCRTERA: ECHOE. LCRTKIL: ECHOKE. LPRTERA: ECHOPRT.
     LCTLECH: ECHOCTL. LTOSTOP, LFLUSHO, LNOFLSH, LPENDIN: TOSTOP, FLUSHO, NOFLSH,
     PENDIN.
   - LDECCTQ: IXANY off. LPASS8: ISTRIP off. LLITOUT: OPOST off.
   - LNOHANG: HUPCL off. LRTSCTS: CRTSCTS.
   The characters: tchars (TIOCGETC, TIOCSETC) and ltchars (TIOCGLTC, TIOCSLTC).

   No driver equivalent: IXON, which is always on unless VSTART and VSTOP are
   disabled; ECHOK; ECHONL; IEXTEN, always on; parity, character size, and
   stop bits, always 8 bits with no parity. VMIN and VTIME are stored for each
   descriptor, and read ignores them. */

#include <errno.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/select.h>
#include <sys/time.h>

/* The sgtty flag. termios.h replaces this name with the POSIX flag. */
enum { DRIVER_ECHO = ECHO };

#include <termios.h>

/* How often TCSADRAIN checks the output queue. */
#define DRAIN_POLL_MICROSECONDS 20000L

/* A POSIX flag and the native flag that stands for it. */
struct flag_pair {
  tcflag_t posix;
  int native;
};

/* c_lflag bits held in the local mode word. */
static const struct flag_pair local_flags[] = {
    {ECHOE, LCRTERA},   {ECHOKE, LCRTKIL}, {ECHOPRT, LPRTERA}, {ECHOCTL, LCTLECH},
    {TOSTOP, LTOSTOP},  {FLUSHO, LFLUSHO}, {NOFLSH, LNOFLSH},  {PENDIN, LPENDIN},
};

/* The local mode bits that tcsetattr sets. Others, such as LCRTBS, are kept. */
static const int local_mask = LCRTERA | LCRTKIL | LPRTERA | LCTLECH |
                              LTOSTOP | LFLUSHO | LNOFLSH | LPENDIN | LDECCTQ |
                              LPASS8 | LLITOUT | LNOHANG | LRTSCTS;

/* VMIN and VTIME of a descriptor as last set, since the driver does not hold
   them. */
static struct {
  bool set;
  cc_t min;
  cc_t time;
} saved[NOFILE];

int tcgetattr(int descriptor, struct termios *terminal) {
  struct sgttyb mode;
  struct tchars characters;
  struct ltchars local_characters;
  int local;
  if (ioctl(descriptor, TIOCGETP, &mode) < 0) return -1;
  if (ioctl(descriptor, TIOCGETC, &characters) < 0) return -1;
  if (ioctl(descriptor, TIOCGLTC, &local_characters) < 0) return -1;
  if (ioctl(descriptor, TIOCLGET, &local) < 0) return -1;

  terminal->c_iflag = IXON;
  terminal->c_oflag = 0;
  terminal->c_cflag = CS8 | CREAD;
  terminal->c_lflag = IEXTEN;
  if (mode.sg_flags & TANDEM) terminal->c_iflag |= IXOFF;
  if (!(local & LDECCTQ)) terminal->c_iflag |= IXANY;
  if (mode.sg_flags & XTABS) terminal->c_oflag |= OXTABS;
  if (!(local & LNOHANG)) terminal->c_cflag |= HUPCL;
  if (local & LRTSCTS) terminal->c_cflag |= CRTSCTS;
  if (mode.sg_flags & RAW) {
    terminal->c_iflag &= ~IXON;
  } else {
    if (!(local & LPASS8)) terminal->c_iflag |= ISTRIP;
    if (!(local & LLITOUT)) terminal->c_oflag |= OPOST;
    terminal->c_lflag |= ISIG;
    if (!(mode.sg_flags & CBREAK)) terminal->c_lflag |= ICANON;
    if (mode.sg_flags & CRMOD) {
      terminal->c_iflag |= ICRNL;
      terminal->c_oflag |= ONLCR;
    }
  }
  if (mode.sg_flags & DRIVER_ECHO) terminal->c_lflag |= ECHO;
  for (size_t i = 0; i < sizeof local_flags / sizeof local_flags[0]; i++) {
    if (local & local_flags[i].native) terminal->c_lflag |= local_flags[i].posix;
  }

  terminal->c_cc[VERASE] = mode.sg_erase;
  terminal->c_cc[VKILL] = mode.sg_kill;
  terminal->c_cc[VINTR] = characters.t_intrc;
  terminal->c_cc[VQUIT] = characters.t_quitc;
  terminal->c_cc[VSTART] = characters.t_startc;
  terminal->c_cc[VSTOP] = characters.t_stopc;
  terminal->c_cc[VEOF] = characters.t_eofc;
  terminal->c_cc[VEOL] = characters.t_brkc;
  terminal->c_cc[VSUSP] = local_characters.t_suspc;
  terminal->c_cc[VDSUSP] = local_characters.t_dsuspc;
  terminal->c_cc[VREPRINT] = local_characters.t_rprntc;
  terminal->c_cc[VDISCARD] = local_characters.t_flushc;
  terminal->c_cc[VWERASE] = local_characters.t_werasc;
  terminal->c_cc[VLNEXT] = local_characters.t_lnextc;
  const bool known = descriptor >= 0 && descriptor < NOFILE && saved[descriptor].set;
  terminal->c_cc[VMIN] = known ? saved[descriptor].min : 1;
  terminal->c_cc[VTIME] = known ? saved[descriptor].time : 0;
  terminal->c_ispeed = mode.sg_ispeed;
  terminal->c_ospeed = mode.sg_ospeed;
  return 0;
}

/* Wait until the output queue of descriptor is empty. */
static int drain(int descriptor) {
  for (;;) {
    int queued;
    struct timeval pause = {0, DRAIN_POLL_MICROSECONDS};
    if (ioctl(descriptor, TIOCOUTQ, &queued) < 0) return -1;
    if (queued == 0) return 0;
    if (select(0, NULL, NULL, NULL, &pause) < 0 && errno != EINTR) return -1;
  }
}

int tcsetattr(int descriptor, int action, const struct termios *terminal) {
  struct sgttyb mode;
  struct tchars characters;
  struct ltchars local_characters;
  int local;
  if ((action != TCSANOW && action != TCSADRAIN && action != TCSAFLUSH) ||
      terminal->c_ispeed > B38400 || terminal->c_ospeed > B38400) {
    errno = EINVAL;
    return -1;
  }
  if (ioctl(descriptor, TIOCGETP, &mode) < 0) return -1;
  if (ioctl(descriptor, TIOCLGET, &local) < 0) return -1;

  mode.sg_flags &= ~(RAW | CBREAK | CRMOD | DRIVER_ECHO | TANDEM | XTABS);
  if (!(terminal->c_lflag & (ICANON | ISIG)))
    mode.sg_flags |= RAW;
  else if (!(terminal->c_lflag & ICANON))
    mode.sg_flags |= CBREAK;
  if ((terminal->c_iflag & ICRNL) ||
      ((terminal->c_oflag & OPOST) && (terminal->c_oflag & ONLCR)))
    mode.sg_flags |= CRMOD;
  if (terminal->c_lflag & ECHO) mode.sg_flags |= DRIVER_ECHO;
  if (terminal->c_iflag & IXOFF) mode.sg_flags |= TANDEM;
  if (terminal->c_oflag & OXTABS) mode.sg_flags |= XTABS;

  local &= ~local_mask;
  for (size_t i = 0; i < sizeof local_flags / sizeof local_flags[0]; i++) {
    if (terminal->c_lflag & local_flags[i].posix) local |= local_flags[i].native;
  }
  if (!(terminal->c_iflag & IXANY)) local |= LDECCTQ;
  if (!(terminal->c_iflag & ISTRIP)) local |= LPASS8;
  if (!(terminal->c_oflag & OPOST)) local |= LLITOUT;
  if (!(terminal->c_cflag & HUPCL)) local |= LNOHANG;
  if (terminal->c_cflag & CRTSCTS) local |= LRTSCTS;

  mode.sg_erase = terminal->c_cc[VERASE];
  mode.sg_kill = terminal->c_cc[VKILL];
  /* An input speed of 0 is the output speed. */
  mode.sg_ispeed = terminal->c_ispeed != B0 ? terminal->c_ispeed : terminal->c_ospeed;
  mode.sg_ospeed = terminal->c_ospeed;

  characters.t_intrc = terminal->c_cc[VINTR];
  characters.t_quitc = terminal->c_cc[VQUIT];
  characters.t_startc = terminal->c_cc[VSTART];
  characters.t_stopc = terminal->c_cc[VSTOP];
  characters.t_eofc = terminal->c_cc[VEOF];
  characters.t_brkc = terminal->c_cc[VEOL];
  local_characters.t_suspc = terminal->c_cc[VSUSP];
  local_characters.t_dsuspc = terminal->c_cc[VDSUSP];
  local_characters.t_rprntc = terminal->c_cc[VREPRINT];
  local_characters.t_flushc = terminal->c_cc[VDISCARD];
  local_characters.t_werasc = terminal->c_cc[VWERASE];
  local_characters.t_lnextc = terminal->c_cc[VLNEXT];

  if (action == TCSADRAIN && drain(descriptor) < 0) return -1;
  if (ioctl(descriptor, TIOCSETC, &characters) < 0) return -1;
  if (ioctl(descriptor, TIOCSLTC, &local_characters) < 0) return -1;
  if (ioctl(descriptor, TIOCLSET, &local) < 0) return -1;
  /* TIOCSETP waits for output to drain and flushes input. */
  if (ioctl(descriptor, action == TCSAFLUSH ? TIOCSETP : TIOCSETN, &mode) < 0)
    return -1;

  if (descriptor >= 0 && descriptor < NOFILE) {
    saved[descriptor].set = true;
    saved[descriptor].min = terminal->c_cc[VMIN];
    saved[descriptor].time = terminal->c_cc[VTIME];
  }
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

/* Store speed in *field if the driver has it. */
static int set_speed(speed_t *field, speed_t speed) {
  if (speed > B38400) {
    errno = EINVAL;
    return -1;
  }
  *field = speed;
  return 0;
}

int cfsetispeed(struct termios *terminal, speed_t speed) {
  return set_speed(&terminal->c_ispeed, speed);
}

int cfsetospeed(struct termios *terminal, speed_t speed) {
  return set_speed(&terminal->c_ospeed, speed);
}
