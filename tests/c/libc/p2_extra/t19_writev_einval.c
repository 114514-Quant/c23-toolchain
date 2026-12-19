// FEATURES: libc.sys_uio.writev
// A negative iovcnt is rejected with -1 and EINVAL.
#include <errno.h>
#include <sys/uio.h>

int main(void) {
	struct iovec iov[1];
	iov[0].iov_base = "x";
	iov[0].iov_len = 1;
	errno = 0;
	if (writev(1, iov, -1) != -1) return 1;
	if (errno != EINVAL) return 2;
	return 0;
}
