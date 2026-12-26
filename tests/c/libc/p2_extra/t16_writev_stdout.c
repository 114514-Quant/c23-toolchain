// FEATURES: libc.sys_uio.writev libc.sys_uio.struct_iovec
// writev() gathers three buffers into one stream and returns the total
// number of bytes written.
#include <sys/uio.h>

int main(void) {
	struct iovec iov[3];
	iov[0].iov_base = "abc|";
	iov[0].iov_len = 4;
	iov[1].iov_base = "def|";
	iov[1].iov_len = 4;
	iov[2].iov_base = "ghi\n";
	iov[2].iov_len = 4;
	if (writev(1, iov, 3) != 12) return 1;
	return 0;
}
