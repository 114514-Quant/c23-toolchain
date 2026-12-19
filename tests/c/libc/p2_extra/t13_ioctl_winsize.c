// FEATURES: libc.sys_ioctl.ioctl libc.sys_ioctl.TIOCGWINSZ libc.sys_ioctl.struct_winsize
// TIOCGWINSZ on a terminal succeeds; on a non-tty descriptor (the test
// runner's pipes) it fails with -1 and ENOTTY.  Both outcomes are accepted
// so the test does not depend on how stdout is connected.
#include <sys/ioctl.h>
#include <errno.h>

int main(void) {
	struct winsize ws;
	int r = ioctl(1, TIOCGWINSZ, &ws);
	if (r == 0) {
		if (ws.ws_row == 0 && ws.ws_col == 0) {
			/* a terminal that reports no size yet is still valid */
			return 0;
		}
		return 0;
	}
	if (r != -1) return 1;
	if (errno != ENOTTY) return 2;
	return 0;
}
