/* Compiled only. kilo and many other programs include termios.h first, and native
   sys/ioctl.h must not then replace the POSIX flags. */

#include <termios.h>
#include <sys/ioctl.h>

static_assert(ECHO == 0x0001, "POSIX ECHO");
static_assert(NOFLSH == 0x0080, "POSIX NOFLSH");
static_assert(TOSTOP == 0x0100, "POSIX TOSTOP");
static_assert(LTOSTOP == 0x0040, "native LTOSTOP");
static_assert(LNOFLSH == (int)0x8000, "native LNOFLSH");
