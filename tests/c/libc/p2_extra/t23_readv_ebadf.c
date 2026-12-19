// FEATURES: libc.sys_uio.readv
// readv() on a descriptor that is not open fails with -1 and EBADF.
#include <errno.h>
#include <sys/uio.h>

int main(void) {
	char buf[4];
	struct iovec iov[1];
	iov[0].iov_base = buf;
	iov[0].iov_len = 4;
	if (readv(9999, iov, 1) != -1) return 1;
	if (errno != EBADF) return 2;
	return 0;
}
