/* Compiled only. kilo and many other programs include termios.h first, and native
   sys/ioctl.h must not then replace the POSIX flags. */

#include <termios.h>
#include <sys/ioctl.h>

static_assert(ECHO == 0x0001, "POSIX ECHO");
static_assert(NOFLSH == 0x0080, "POSIX NOFLSH");
static_assert(TOSTOP == 0x0100, "POSIX TOSTOP");
static_assert(LTOSTOP == 0x0040, "native LTOSTOP");
static_assert(LNOFLSH == (int)0x8000, "native LNOFLSH");
static_assert(FLUSHO == 0x1000, "POSIX FLUSHO");
static_assert(PENDIN == 0x2000, "POSIX PENDIN");
static_assert(LFLUSHO == 0x0080, "native LFLUSHO");
static_assert(LPENDIN == 0x2000, "native LPENDIN");
