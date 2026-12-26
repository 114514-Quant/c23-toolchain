// FEATURES: libc.sys_uio.writev libc.sys_uio.struct_iovec
// A zero-length iovec contributes nothing; writev() returns the total of
// the nonempty buffers.
#include <sys/ioctl.h>
#include <sys/uio.h>

int main(void) {
	struct iovec iov[3];
	iov[0].iov_base = "";
	iov[0].iov_len = 0;
	iov[1].iov_base = "x";
	iov[1].iov_len = 1;
	iov[2].iov_base = "";
	iov[2].iov_len = 0;
	if (writev(1, iov, 3) != 1) return 1;
	return 0;
}
