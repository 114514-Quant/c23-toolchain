#define _DEFAULT_SOURCE
/* stat.c — file status, permissions and timestamps. phase 2 (ELEC-500, PH2-POSIX-FS).
 *
 * Thin wrappers over the raw Linux x86-64 syscalls of
 * libc/src/internal/syscall.h.  stat()/lstat() go through SYS_newfstatat
 * (the modern x86-64 stat interface); fstat() uses SYS_fstat, which fills
 * the same struct stat.  umask() never fails, so it uses the raw syscall.
 */

#include <sys/stat.h>
#include <fcntl.h>              /* AT_FDCWD, AT_SYMLINK_NOFOLLOW */
#include "../../internal/syscall.h"

int stat(const char *restrict path, struct stat *restrict buf)
{
	return (int)__syscall_ret(__syscall4(SYS_newfstatat, (long)AT_FDCWD,
					     (long)path, (long)buf, 0));
}

int lstat(const char *restrict path, struct stat *restrict buf)
{
	return (int)__syscall_ret(__syscall4(SYS_newfstatat, (long)AT_FDCWD,
					     (long)path, (long)buf,
					     AT_SYMLINK_NOFOLLOW));
}

int fstat(int fd, struct stat *buf)
{
	return (int)__syscall_ret(__syscall2(SYS_fstat, fd, (long)buf));
}

int fstatat(int dirfd, const char *restrict path, struct stat *restrict buf,
            int flags)
{
	return (int)__syscall_ret(__syscall4(SYS_newfstatat, dirfd, (long)path,
					     (long)buf, flags));
}

int mkdir(const char *path, mode_t mode)
{
	return (int)__syscall_ret(__syscall2(SYS_mkdir, (long)path, (long)mode));
}

int mkdirat(int dirfd, const char *path, mode_t mode)
{
	return (int)__syscall_ret(__syscall3(SYS_mkdirat, dirfd, (long)path,
					     (long)mode));
}

int chmod(const char *path, mode_t mode)
{
	return (int)__syscall_ret(__syscall2(SYS_chmod, (long)path, (long)mode));
}

int fchmod(int fd, mode_t mode)
{
	return (int)__syscall_ret(__syscall2(SYS_fchmod, fd, (long)mode));
}

int fchmodat(int dirfd, const char *path, mode_t mode, int flags)
{
	return (int)__syscall_ret(__syscall4(SYS_fchmodat, dirfd, (long)path,
					     (long)mode, flags));
}

mode_t umask(mode_t cmask)
{
	return (mode_t)__syscall1(SYS_umask, (long)cmask);
}

int mkfifo(const char *path, mode_t mode)
{
	return mknod(path, (mode_t)(mode & ~S_IFMT) | S_IFIFO, 0);
}

int mkfifoat(int dirfd, const char *path, mode_t mode)
{
	return mknodat(dirfd, path, (mode_t)(mode & ~S_IFMT) | S_IFIFO, 0);
}

int mknod(const char *path, mode_t mode, dev_t dev)
{
	return (int)__syscall_ret(__syscall3(SYS_mknod, (long)path, (long)mode,
					     (long)dev));
}

int mknodat(int dirfd, const char *path, mode_t mode, dev_t dev)
{
	return (int)__syscall_ret(__syscall4(SYS_mknodat, dirfd, (long)path,
					     (long)mode, (long)dev));
}

int futimens(int fd, const struct timespec times[2])
{
	return utimensat(fd, 0, times, 0);
}

int utimensat(int dirfd, const char *path, const struct timespec times[2],
              int flags)
{
	return (int)__syscall_ret(__syscall4(SYS_utimensat, dirfd, (long)path,
					     (long)times, flags));
}
