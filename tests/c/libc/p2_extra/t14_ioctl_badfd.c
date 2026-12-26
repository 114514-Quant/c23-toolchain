// FEATURES: libc.sys_ioctl.ioctl libc.sys_ioctl.TIOCGWINSZ
// ioctl() on a descriptor that is not open fails with -1 and EBADF,
// whatever the request.
#include <sys/ioctl.h>
#include <errno.h>

int main(void) {
	struct winsize ws;
	errno = 0;
	if (ioctl(9999, TIOCGWINSZ, &ws) != -1) return 1;
	if (errno != EBADF) return 2;
	errno = 0;
	if (ioctl(-1, TIOCGWINSZ, &ws) != -1) return 3;
	if (errno != EBADF) return 4;
	return 0;
}
