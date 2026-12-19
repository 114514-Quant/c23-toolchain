/* uio.c — readv() and writev(): scatter/gather I/O. lean-c23 phase 2
 * (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * Thin wrappers over SYS_readv (19) and SYS_writev (20). The kernel takes
 * the same struct iovec array that <sys/uio.h> declares (the POSIX layout
 * { void *iov_base; size_t iov_len; } is also the x86-64 kernel ABI) and
 * validates the arguments itself: EINVAL for a negative or over-IOV_MAX
 * iovcnt, EBADF for a bad descriptor, EFAULT for an inaccessible buffer.
 * Like every raw-syscall wrapper, __syscall_ret turns a -errno result into
 * -1 plus errno.
 */
#include <sys/uio.h>
#include "../../internal/syscall.h"

ssize_t readv(int fd, const struct iovec *iov, int iovcnt)
{
	return __syscall_ret(__syscall3(SYS_readv, fd, (long)iov, iovcnt));
}

ssize_t writev(int fd, const struct iovec *iov, int iovcnt)
{
	return __syscall_ret(__syscall3(SYS_writev, fd, (long)iov, iovcnt));
}
