/* posix_stdio.c — POSIX stdio extensions: fd interop, wide-offset seeking,
 * lock stubs and unlocked fast paths. lean-c23 phase 2 (ELEC-522).
 *
 * Every stream-creation path shares the dynamic allocator of stdio.c
 * (__c23_file_alloc): each FILE is one malloc block holding the struct and
 * its default BUFSIZ buffer, so the number of streams is limited only by
 * file descriptors and memory — there is no static pool.  Memory streams
 * assign their own buffer instead of the built-in one.
 */

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include "../../internal/stdio_impl.h"
#include "../../internal/syscall.h"

/* --- file descriptor interop --------------------------------------------- */

int fileno(FILE *stream)
{
	if (stream == NULL || stream->fd < 0) {
		errno = EBADF;
		return -1;
	}
	return stream->fd;
}

FILE *fdopen(int fd, const char *mode)
{
	if (mode == NULL || *mode == '\0') {
		errno = EINVAL;
		return NULL;
	}
	if (fd < 0) {
		errno = EBADF;
		return NULL;
	}

	int flags = 0;
	for (const char *m = mode; *m; m++) {
		switch (*m) {
		case 'r':
			flags |= _C23_F_READ;
			break;
		case 'w':
			flags |= _C23_F_WRITE;
			break;
		case 'a':
			flags |= _C23_F_WRITE | _C23_F_APPEND;
			break;
		case '+':
			flags |= _C23_F_READ | _C23_F_WRITE;
			break;
		case 'b':
			break;
		default:
			errno = EINVAL;
			return NULL;
		}
	}
	if (!(flags & (_C23_F_READ | _C23_F_WRITE))) {
		errno = EINVAL;
		return NULL;
	}

	/* The mode must not contradict the descriptor's access mode. */
	int acc = __syscall_ret(__syscall3(SYS_fcntl, (long)fd, F_GETFL, 0L));

	if (acc < 0)
		return NULL; /* errno from fcntl(2) */
	acc &= O_ACCMODE;
	if ((flags & _C23_F_READ) && !(acc == O_RDONLY || acc == O_RDWR)) {
		errno = EINVAL;
		return NULL;
	}
	if ((flags & _C23_F_WRITE) && !(acc == O_WRONLY || acc == O_RDWR)) {
		errno = EINVAL;
		return NULL;
	}

	FILE *f = __c23_file_alloc(fd, flags & _C23_F_READ,
				   flags & _C23_F_WRITE,
				   flags & _C23_F_APPEND);
	if (f == NULL)
		return NULL; /* errno = ENOMEM */
	f->last_op = (flags & _C23_F_WRITE) ? 2 : 1;
	if (flags & _C23_F_APPEND) {
		/* An append stream starts at the end of the file, so ftell()
		 * reports the file size before the first write (glibc does the
		 * same).  The flush path re-seeks to the end anyway. */
		long end = __syscall3(SYS_lseek, (long)fd, 0L,
				      2L /* SEEK_END */);
		if (end >= 0)
			f->offset = end;
	}
	return f;
}

/* --- wide-offset seeking --------------------------------------------------- */

int fseeko(FILE *stream, off_t offset, int whence)
{
	/* off_t is `long` on this 64-bit target, identical to fseek's type. */
	return fseek(stream, offset, whence);
}

off_t ftello(FILE *stream)
{
	return ftell(stream);
}

/* --- single-thread lock stubs and unlocked fast paths ---------------------- */

/* The POSIX stdio locking interface (flockfile/ftrylockfile/funlockfile and the *_unlocked
 * functions) lives in libc/src/stdio/stdio.c (PH2-LIBC-REENTRANT-STDIO, FIX-P2-MAN19). */
