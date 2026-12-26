#define _DEFAULT_SOURCE
/* fcntl.c — open() family and fcntl(). lean-c23 phase 2 (ELEC-500, PH2-POSIX-FS).
 *
 * Thin wrappers over the raw Linux x86-64 syscalls of
 * libc/src/internal/syscall.h.  open()/openat() are variadic: the mode
 * argument is present only when the caller may have supplied one (O_CREAT);
 * reading it otherwise would be undefined, so it is extracted only when
 * O_CREAT is set and defaults to 0.  fcntl() extracts the variadic argument
 * for the commands that take one: an int for F_DUPFD/F_DUPFD_CLOEXEC/
 * F_SETFD/F_SETFL/F_SETOWN, and a `struct flock *` for the record-lock
 * commands F_GETLK/F_SETLK/F_SETLKW (passed to the kernel unchanged).
 */

#include <fcntl.h>
#include <stdarg.h>
#include "../../internal/syscall.h"

int open(const char *path, int flags, ...)
{
	mode_t mode = 0;
	if (flags & O_CREAT) {
		va_list ap;
		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	return (int)__syscall_ret(__syscall4(SYS_openat, (long)AT_FDCWD,
					     (long)path, flags, (long)mode));
}

int openat(int dirfd, const char *path, int flags, ...)
{
	mode_t mode = 0;
	if (flags & O_CREAT) {
		va_list ap;
		va_start(ap, flags);
		mode = (mode_t)va_arg(ap, int);
		va_end(ap);
	}
	return (int)__syscall_ret(__syscall4(SYS_openat, dirfd, (long)path,
					     flags, (long)mode));
}

int creat(const char *path, mode_t mode)
{
	return open(path, O_CREAT | O_WRONLY | O_TRUNC, mode);
}

int fcntl(int fd, int cmd, ...)
{
	long arg = 0;
	switch (cmd) {
	case F_DUPFD:
	case F_DUPFD_CLOEXEC:
	case F_SETFD:
	case F_SETFL:
	case F_SETOWN: {
		va_list ap;
		va_start(ap, cmd);
		arg = va_arg(ap, int);
		va_end(ap);
		break;
	}
	case F_GETLK:
	case F_SETLK:
	case F_SETLKW: {
		/* record locking: the third argument is a `struct flock *` */
		va_list ap;
		va_start(ap, cmd);
		arg = (long)va_arg(ap, void *);
		va_end(ap);
		break;
	}
	}
	return (int)__syscall_ret(__syscall3(SYS_fcntl, fd, cmd, arg));
}
