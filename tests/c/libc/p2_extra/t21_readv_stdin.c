// FEATURES: libc.sys_uio.readv libc.sys_uio.struct_iovec
// STDIN: t21_readv_stdin.data
// readv() scatters the input across the iovec buffers in order; repeated
// calls until EOF reassemble the whole input.
#include <sys/uio.h>
#include <string.h>

int main(void) {
	char b1[8], b2[64];
	struct iovec iov[2];
	char all[128];
	size_t total = 0;
	long n;

	iov[0].iov_base = b1;
	iov[0].iov_len = 8;
	iov[1].iov_base = b2;
	iov[1].iov_len = 64;

	while ((n = readv(0, iov, 2)) > 0) {
		size_t first = (size_t)n < 8 ? (size_t)n : 8;
		if (total + (size_t)n > sizeof all) return 5;
		memcpy(all + total, b1, first);
		total += first;
		if ((size_t)n > 8) {
			memcpy(all + total, b2, (size_t)n - 8);
			total += (size_t)n - 8;
		}
	}
	if (n < 0) return 1;
	if (total != 18) return 2;
	if (memcmp(all, "hello readv world\n", 18) != 0) return 3;
	return 0;
}
