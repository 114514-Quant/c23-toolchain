// FEATURES: libc.termios.tcgetattr libc.termios.tcsetattr libc.termios.TCSANOW
// tcgetattr()/tcsetattr() are the TCGETS/TCSETS ioctls: on a terminal they
// round-trip the settings, on a non-tty descriptor they fail with -1 and
// ENOTTY.  Both outcomes are accepted so the test does not depend on how
// stdout is connected.
#include <termios.h>
#include <errno.h>

int main(void) {
	struct termios t;
	int r = tcgetattr(1, &t);
	if (r == 0) {
		if (tcsetattr(1, TCSANOW, &t) != 0) return 1;   /* no-op set must succeed */
		return 0;
	}
	if (r != -1) return 2;
	if (errno != ENOTTY) return 3;
	if (tcsetattr(1, TCSANOW, &t) == 0) return 4;       /* non-tty cannot be set */
	if (tcsetattr(1, TCSADRAIN, &t) == 0) return 5;
	if (tcsetattr(1, TCSAFLUSH, &t) == 0) return 6;
	if (errno != ENOTTY) return 7;
	return 0;
}
