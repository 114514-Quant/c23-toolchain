// FEATURES: libc.sys_uio.writev
// writev() with iovcnt == 0 writes nothing and returns 0.
#include <sys/uio.h>

int main(void) {
	struct iovec iov[1];
	iov[0].iov_base = "never written";
	iov[0].iov_len = 13;
	if (writev(1, iov, 0) != 0) return 1;
	return 0;
}
