#define _DEFAULT_SOURCE 1
/* unistd_fs.c — POSIX file system operations on raw Linux system calls.
 * lean-c23 phase 2 (ELEC-500), task PH2-POSIX-UNISTD.
 */
#include <unistd.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <limits.h>
#include "../../internal/syscall.h"

/* AT_FDCWD for the *at() functions (Linux ABI). */
#define AT_FDCWD -100

int access(const char *path, int mode)
{
	return (int)__syscall_ret(__syscall2(SYS_access, (long)path, mode));
}

int faccessat(int dirfd, const char *path, int mode, int flags)
{
	return (int)__syscall_ret(__syscall4(SYS_faccessat, dirfd, (long)path, mode, flags));
}

int unlink(const char *path)
{
	return (int)__syscall_ret(__syscall1(SYS_unlink, (long)path));
}

int unlinkat(int dirfd, const char *path, int flags)
{
	return (int)__syscall_ret(__syscall3(SYS_unlinkat, dirfd, (long)path, flags));
}

int rmdir(const char *path)
{
	return (int)__syscall_ret(__syscall1(SYS_rmdir, (long)path));
}

int link(const char *oldpath, const char *newpath)
{
	return (int)__syscall_ret(__syscall2(SYS_link, (long)oldpath, (long)newpath));
}

int linkat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath, int flags)
{
	return (int)__syscall_ret(__syscall5(SYS_linkat, olddirfd, (long)oldpath, newdirfd, (long)newpath, flags));
}

int symlink(const char *target, const char *linkpath)
{
	return (int)__syscall_ret(__syscall2(SYS_symlink, (long)target, (long)linkpath));
}

int symlinkat(const char *target, int newdirfd, const char *linkpath)
{
	return (int)__syscall_ret(__syscall3(SYS_symlinkat, (long)target, newdirfd, (long)linkpath));
}

ssize_t readlink(const char *path, char *buf, size_t bufsiz)
{
	return __syscall_ret(__syscall3(SYS_readlink, (long)path, (long)buf, bufsiz));
}

ssize_t readlinkat(int dirfd, const char *path, char *buf, size_t bufsiz)
{
	return __syscall_ret(__syscall4(SYS_readlinkat, dirfd, (long)path, (long)buf, bufsiz));
}

int chdir(const char *path)
{
	return (int)__syscall_ret(__syscall1(SYS_chdir, (long)path));
}

int fchdir(int fd)
{
	return (int)__syscall_ret(__syscall1(SYS_fchdir, fd));
}

char *getcwd(char *buf, size_t size)
{
	char *out = buf;
	long r;

	if (out == 0) {
		if (size == 0)
			size = PATH_MAX;
		out = malloc(size);
		if (out == 0) {
			errno = ENOMEM;
			return 0;
		}
	}
	r = __syscall2(SYS_getcwd, (long)out, size);
	if (r < 0) {
		__syscall_ret(r);
		if (buf == 0)
			free(out);
		return 0;
	}
	return out;
}

int fchown(int fd, uid_t owner, gid_t group)
{
	return (int)__syscall_ret(__syscall3(SYS_fchown, fd, owner, group));
}

int chown(const char *path, uid_t owner, gid_t group)
{
	return (int)__syscall_ret(__syscall3(SYS_chown, (long)path, owner, group));
}

int lchown(const char *path, uid_t owner, gid_t group)
{
	return (int)__syscall_ret(__syscall3(SYS_lchown, (long)path, owner, group));
}
