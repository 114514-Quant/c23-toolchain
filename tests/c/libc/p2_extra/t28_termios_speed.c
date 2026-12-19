#define _DEFAULT_SOURCE
// FEATURES: libc.termios.cfsetispeed libc.termios.cfgetispeed libc.termios.cfsetospeed libc.termios.cfgetospeed libc.termios.struct_termios
// The speed helpers operate on the CBAUD bits of c_cflag (the Linux ABI:
// TCSETS applies c_cflag, so that is where a speed must land to have any
// effect).  Non-CBAUD bits of c_cflag are
// preserved, and Linux has a single speed field: input speed == output speed.
#include <termios.h>
#include <errno.h>
#include <string.h>

int main(void) {
	struct termios t;

	/* start from a fully initialized structure */
	memset(&t, 0, sizeof t);

	/* cfsetospeed writes the CBAUD bits of c_cflag */
	if (cfsetospeed(&t, B9600) != 0) return 1;
	if ((t.c_cflag & CBAUD) != B9600) return 2;
	if (cfgetospeed(&t) != B9600) return 4;

	/* non-CBAUD bits of c_cflag must be preserved */
	t.c_cflag |= CS8;
	if (cfsetospeed(&t, B115200) != 0) return 5;
	if ((t.c_cflag & CSIZE) != CS8) return 6;
	if ((t.c_cflag & CBAUD) != B115200) return 7;
	if (cfgetospeed(&t) != B115200) return 8;

	/* input speed follows output speed (one speed field on Linux) */
	if (cfgetispeed(&t) != B115200) return 9;
	if (cfsetispeed(&t, B2400) != 0) return 10;
	if (cfgetispeed(&t) != B2400) return 11;
	if (cfgetospeed(&t) != B2400) return 12;

	/* cfsetispeed(0) succeeds and leaves the output speed alone (POSIX: input speed 0 means
	   "same as the output speed"; what cfgetispeed then reports differs between libcs) */
	if (cfsetispeed(&t, 0) != 0) return 13;
	if (cfgetospeed(&t) != B2400) return 14;

	/* bits outside CBAUD are rejected with EINVAL, state unchanged */
	errno = 0;
	if (cfsetospeed(&t, 0x10000u) == 0) return 15;
	if (errno != EINVAL) return 16;
	if ((t.c_cflag & CBAUD) != B2400) return 17;

	/* a cleared struct reports B0 */
	memset(&t, 0, sizeof t);
	if (cfgetospeed(&t) != B0) return 19;
	if (cfgetispeed(&t) != B0) return 20;
	return 0;
}
