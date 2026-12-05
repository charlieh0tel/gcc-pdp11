/* POSIX terminal interface over the 4.3BSD terminal driver. See lib/termios.c
   for the mapping. VMIN and VTIME are stored, and read(2) ignores them. */
#ifndef _COMPAT_TERMIOS_H_
#define _COMPAT_TERMIOS_H_

#include <sys/ioctl.h>
#include <sys/types.h>

/* Native sys/ioctl.h has sgtty flags with these names and other values. With it
   included here, its guard keeps the POSIX values in either include order. */
#undef ECHO
#undef FLUSHO
#undef NOFLSH
#undef PENDIN
#undef TOSTOP
/* Native local mode bits, defined from the sgtty flags above. */
#undef LFLUSHO
#undef LNOFLSH
#undef LPENDIN
#undef LTOSTOP
#define LFLUSHO ((int)(0x00800000UL >> 16))
#define LNOFLSH ((int)(0x80000000UL >> 16))
#define LPENDIN ((int)(0x20000000UL >> 16))
#define LTOSTOP ((int)(0x00400000UL >> 16))

typedef unsigned short tcflag_t;
typedef unsigned char cc_t;
typedef unsigned short speed_t;

#define VEOF 0
#define VEOL 1
#define VERASE 2
#define VKILL 3
#define VINTR 4
#define VQUIT 5
#define VSUSP 6
#define VSTART 7
#define VSTOP 8
#define VMIN 9
#define VTIME 10
#define VDSUSP 11
#define VREPRINT 12
#define VDISCARD 13
#define VWERASE 14
#define VLNEXT 15
#define NCCS 16

/* c_iflag */
#define BRKINT 0x0001
#define ICRNL 0x0002
#define IGNBRK 0x0004
#define IGNCR 0x0008
#define IGNPAR 0x0010
#define INLCR 0x0020
#define INPCK 0x0040
#define ISTRIP 0x0080
#define IXANY 0x0100
#define IXOFF 0x0200
#define IXON 0x0400
#define PARMRK 0x0800

/* c_oflag */
#define OPOST 0x0001
#define ONLCR 0x0002
#define OXTABS 0x0004

/* c_cflag */
#define CS5 0x0000
#define CS6 0x0001
#define CS7 0x0002
#define CS8 0x0003
#define CSIZE 0x0003
#define CSTOPB 0x0004
#define CREAD 0x0008
#define PARENB 0x0010
#define PARODD 0x0020
#define HUPCL 0x0040
#define CLOCAL 0x0080
#define CRTSCTS 0x0100

/* c_lflag */
#define ECHO 0x0001
#define ECHOE 0x0002
#define ECHOK 0x0004
#define ECHONL 0x0008
#define ICANON 0x0010
#define IEXTEN 0x0020
#define ISIG 0x0040
#define NOFLSH 0x0080
#define TOSTOP 0x0100
#define ECHOKE 0x0200
#define ECHOPRT 0x0400
#define ECHOCTL 0x0800
#define FLUSHO 0x1000
#define PENDIN 0x2000

/* Actions for tcsetattr. */
#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2

/* Speeds, using the native sg_ispeed codes. */
#define B0 0
#define B50 1
#define B75 2
#define B110 3
#define B134 4
#define B150 5
#define B200 6
#define B300 7
#define B600 8
#define B1200 9
#define B1800 10
#define B2400 11
#define B4800 12
#define B9600 13
#define B19200 14
#define B38400 15

struct termios {
  tcflag_t c_iflag;
  tcflag_t c_oflag;
  tcflag_t c_cflag;
  tcflag_t c_lflag;
  cc_t c_cc[NCCS];
  speed_t c_ispeed;
  speed_t c_ospeed;
};

speed_t cfgetispeed(const struct termios *);
speed_t cfgetospeed(const struct termios *);
void cfmakeraw(struct termios *);
int cfsetispeed(struct termios *, speed_t);
int cfsetospeed(struct termios *, speed_t);
int tcgetattr(int, struct termios *);
int tcsetattr(int, int, const struct termios *);

#endif
