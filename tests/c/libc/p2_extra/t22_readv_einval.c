// FEATURES: libc.sys_uio.readv
// A negative iovcnt is rejected with -1 and EINVAL.
#include <errno.h>
#include <sys/uio.h>

int main(void) {
	char buf[4];
	struct iovec iov[1];
	iov[0].iov_base = buf;
	iov[0].iov_len = 4;
	errno = 0;
	if (readv(0, iov, -1) != -1) return 1;
	if (errno != EINVAL) return 2;
	return 0;
}
