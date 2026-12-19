/* posix_stdio.c — POSIX stdio extensions: fd interop, wide-offset seeking,
 * lock stubs and unlocked fast paths. lean-c23 phase 2 (ELEC-522).
 *
 * The LOCKED stdio contract (libc/src/internal/stdio_impl.h) has a single
 * static stream pool, so the streams created by fdopen()/popen()/fmemopen()
 * /open_memstream() live in a second, private pool defined here.  Foreign
 * FILE objects must always carry a non-NULL buffer (or be unbuffered):
 * stdio.c's ensure_buf() indexes its own pool buffer array with
 * `f - _c23_streams`, which is out of bounds for foreign objects — so
 * _posix_falloc() pre-assigns a BUFSIZ buffer to every slot and the
 * memory-stream code assigns its own buffer.  Foreign slots carry
 * _C23_F_OPEN (the internal "slot holds an open stream" flag, value 64,
 * defined per-TU in stdio.c) so that stdio.c's fclose()/fflush() operate
 * on them normally.
 */

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h> /* atexit */
#include <string.h>
#include <errno.h>
#include "../../internal/stdio_impl.h"
#include "../../internal/syscall.h"

/* Internal flag: this pool slot holds an open stream (same value as the
 * per-TU #define in stdio.c). */
#define _C23_F_OPEN 64

#define NPOS_STREAMS 32

FILE *_posix_falloc(void);
void _posix_exit_flush(void);


static struct _c23_FILE pos_streams[NPOS_STREAMS];
static unsigned char pos_bufs[NPOS_STREAMS][BUFSIZ];
static int pos_exit_registered;

/* Allocate a private-pool slot with a pre-assigned buffer. */
FILE *_posix_falloc(void)
{
	for (int i = 0; i < NPOS_STREAMS; i++) {
		struct _c23_FILE *f = &pos_streams[i];
		if (f->flags & _C23_F_OPEN)
			continue;
		memset(f, 0, sizeof *f);
		f->fd = -1;
		f->buf = pos_bufs[i];
		f->bufsize = BUFSIZ;
		f->bufmode = _IOFBF;
		f->flags = _C23_F_OPEN;
		if (!pos_exit_registered) {
			atexit(_posix_exit_flush);
			pos_exit_registered = 1;
		}
		return (FILE *)f;
	}
	errno = ENOMEM;
	return NULL;
}

/* Flush every open write stream of the private pool at exit.  stdio.c's
 * __c23_flush_all() only walks its own pool. */
void _posix_exit_flush(void)
{
	for (int i = 0; i < NPOS_STREAMS; i++) {
		FILE *f = &pos_streams[i];
		if ((f->flags & _C23_F_OPEN) && (f->flags & _C23_F_WRITE))
			fflush(f);
	}
}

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
	if (mode == NULL || *mode == '\0' || fd < 0) {
		errno = EINVAL;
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

	FILE *f = _posix_falloc();
	if (f == NULL)
		return NULL; /* errno = ENOMEM */
	f->fd = fd;
	f->flags |= flags;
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
