// FEATURES: libc.sys_ioctl.ioctl
// FIONREAD on the (empty) stdout pipe reports 0 bytes available; on a
// non-tty non-pipe descriptor it fails with ENOTTY.  Both are accepted.
#include <sys/ioctl.h>
#include <errno.h>

int main(void) {
	int n = -1;
	int r = ioctl(1, FIONREAD, &n);
	if (r == 0) {
		if (n != 0) return 1;   /* nothing has been written yet */
		return 0;
	}
	if (r != -1) return 2;
	if (errno != ENOTTY) return 3;
	return 0;
}
