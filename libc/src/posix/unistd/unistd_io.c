#define _DEFAULT_SOURCE 1
/* unistd_io.c — POSIX file descriptor operations on raw Linux system calls.
 * lean-c23 phase 2 (ELEC-500), task PH2-POSIX-UNISTD.
 *
 * Every function maps one line onto the x86-64 kernel ABI; errors come back
 * through __syscall_ret(), which sets errno and returns -1.
 */
#include <unistd.h>
#include <errno.h>
#include <stddef.h>
#include "../../internal/syscall.h"

/* open/fcntl flag bits used here (Linux ABI). */
#define O_CLOEXEC 0x80000

ssize_t read(int fd, void *buf, size_t count)
{
	return __syscall_ret(__syscall3(SYS_read, fd, (long)buf, count));
}

ssize_t write(int fd, const void *buf, size_t count)
{
	return __syscall_ret(__syscall3(SYS_write, fd, (long)buf, count));
}

int close(int fd)
{
	return (int)__syscall_ret(__syscall1(SYS_close, fd));
}

off_t lseek(int fd, off_t offset, int whence)
{
	return __syscall_ret(__syscall3(SYS_lseek, fd, offset, whence));
}

ssize_t pread(int fd, void *buf, size_t count, off_t offset)
{
	return __syscall_ret(__syscall4(SYS_pread64, fd, (long)buf, count, offset));
}

ssize_t pwrite(int fd, const void *buf, size_t count, off_t offset)
{
	return __syscall_ret(__syscall4(SYS_pwrite64, fd, (long)buf, count, offset));
}

int dup(int fd)
{
	return (int)__syscall_ret(__syscall1(SYS_dup, fd));
}

int dup2(int fd, int fd2)
{
	return (int)__syscall_ret(__syscall2(SYS_dup2, fd, fd2));
}

int dup3(int fd, int fd2, int flags)
{
	return (int)__syscall_ret(__syscall3(SYS_dup3, fd, fd2, flags));
}

int pipe2(int pipefd[2], int flags)
{
	return (int)__syscall_ret(__syscall2(SYS_pipe2, (long)pipefd, flags));
}

int pipe(int pipefd[2])
{
	return pipe2(pipefd, 0);
}

int fsync(int fd)
{
	return (int)__syscall_ret(__syscall1(SYS_fsync, fd));
}

int fdatasync(int fd)
{
	return (int)__syscall_ret(__syscall1(SYS_fdatasync, fd));
}

int ftruncate(int fd, off_t length)
{
	return (int)__syscall_ret(__syscall2(SYS_ftruncate, fd, length));
}

int truncate(const char *path, off_t length)
{
	return (int)__syscall_ret(__syscall2(SYS_truncate, (long)path, length));
}
