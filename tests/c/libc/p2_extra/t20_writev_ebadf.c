// FEATURES: libc.sys_uio.writev
// writev() on a descriptor that is not open fails with -1 and EBADF.
#include <errno.h>
#include <sys/uio.h>

int main(void) {
	struct iovec iov[1];
	iov[0].iov_base = "x";
	iov[0].iov_len = 1;
	errno = 0;
	if (writev(9999, iov, 1) != -1) return 1;
	if (errno != EBADF) return 2;
	return 0;
}
