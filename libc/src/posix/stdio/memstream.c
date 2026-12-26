/* memstream.c — POSIX memory streams: fmemopen() and open_memstream().
 * lean-c23 phase 2 (ELEC-522); review fixes (ELEC-570, PH2-FIX-LIBC-REV).
 *
 * The LOCKED stdio contract has no per-stream dispatch: every write funnels
 * through fwrite_impl() and every flush through flush_buf(), both driven
 * purely by the FILE buffer fields and the descriptor f->fd.  Memory
 * streams therefore work by mapping their data onto those fields:
 *
 *  - fmemopen() read mode ("r"): the whole user buffer becomes the read
 *    window (rpos = 0, rend = size), so sequential reads, ftell and feof
 *    work.  The stream gets a real, never-producing descriptor on
 *    /dev/null, so refilling past the end of the buffer reads 0 bytes —
 *    a clean end-of-file (EOF indicator set, error indicator clear, as in
 *    glibc) instead of the old failed read() on fd -1.
 *  - fmemopen() write/append mode ("w"/"a"): bytes land in user memory
 *    immediately (the user buffer is the write buffer; wpos accumulates
 *    and is never reset because there is nothing to flush to).  Overflow
 *    (buffer full) fails the flush cleanly — the stream gets the error
 *    indicator and writes return short — rather than wrapping.
 *  - open_memstream(): the stream writes into a private staging buffer
 *    which flush_buf() sends to a pipe.  The read end of that pipe is
 *    O_ASYNC-owned by the process, so a SIGIO handler drains it into the
 *    caller's buffer — growing it with realloc — and keeps *bufp, *sizep
 *    and the NUL terminator in sync after every successful flush, which
 *    is exactly when POSIX says the pair becomes valid (glibc publishes
 *    the pair at flush time the same way).
 *
 * Documented divergences from glibc (consequences of the fixed contract):
 *  - fseek()/fseeko() on memory streams is not supported.
 *  - switching between reading and writing on one memory stream is not
 *    supported (the direction switch would reposition the descriptor).
 *  - a write-mode fmemopen() stream reports a flush error on fclose()/
 *    fflush() with pending data (the data is already in place; there is
 *    nothing to flush it to).
 *  - fileno() on a memory stream reports the internal descriptor instead
 *    of failing: read-mode fmemopen() streams carry their /dev/null
 *    descriptor, open_memstream() streams the write end of their pipe.
 *    Neither is usable for input/output through the raw descriptor.
 */

#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include "../../internal/stdio_impl.h"
#include "../../internal/syscall.h"


#define MEMSTREAM_CAP 65536

/* Parse a memory-stream mode string: returns the stdio flags, or -1. */
static int mem_mode(const char *mode, int *append, int *binary)
{
	*append = 0;
	*binary = 0;
	if (mode == NULL || *mode == '\0')
		return -1;
	int flags = 0;
	switch (*mode++) {
	case 'r':
		flags = _C23_F_READ;
		break;
	case 'w':
		flags = _C23_F_WRITE;
		break;
	case 'a':
		flags = _C23_F_WRITE;
		*append = 1;
		break;
	default:
		return -1;
	}
	for (; *mode; mode++) {
		if (*mode == '+')
			flags |= _C23_F_READ | _C23_F_WRITE;
		else if (*mode == 'b')
			*binary = 1;
		else
			return -1;
	}
	return flags;
}

/* ------------------------------------------------------------------ */
/* open_memstream(): pipe + SIGIO flush hook                           */
/* ------------------------------------------------------------------ */

/* One open_memstream() stream.  The LOCKED flush path (flush_buf in
 * stdio.c) sends the staged bytes to the pipe's write end — the stream's
 * f->fd — and nothing else; no hook runs at flush time.  So the read end
 * is O_ASYNC-owned by the process: the kernel raises SIGIO as soon as a
 * flush lands in the pipe, and the handler below drains it into the
 * caller's buffer.  The flush itself thereby publishes *bufp/*sizep. */
struct memstream {
	int used;        /* slot in use */
	FILE *f;         /* the stream (staging buffer + pipe write end) */
	int pipe_rd;     /* read end: O_NONBLOCK, O_ASYNC, self-owned */
	char **bufp;     /* caller's buffer pointer */
	size_t *sizep;   /* caller's size */
	size_t cap;      /* allocated capacity of *bufp */
};

#define MEMSTREAM_INIT 8

static struct memstream *ms_tab;
static int ms_cap;                       /* allocated entries */
static int ms_live;                      /* number of used entries */
static int ms_have_old;                  /* ms_old_sa is valid */
static struct sigaction ms_old_sa;

/* Publish everything the flush path has put in the pipes: append the
 * drained bytes to each caller buffer, keeping *bufp, *sizep and the NUL
 * terminator current.  Runs from the SIGIO handler — i.e. immediately
 * after each successful flush — so it must never block: the read ends
 * are O_NONBLOCK.  A read of 0 means the write end was closed (fclose()
 * happened) and the entry is released. */
static void ms_drain(void)
{
	for (int i = 0; i < ms_cap; i++) {
		struct memstream *e = &ms_tab[i];

		if (!e->used)
			continue;
		char scratch[256];
		for (;;) {
			long r = __syscall_ret(__syscall3(SYS_read, e->pipe_rd,
					 (long)scratch, sizeof scratch));

			if (r > 0) {
				size_t need = *e->sizep + (size_t)r + 1;

				if (need > e->cap) {
					size_t nc = e->cap != 0 ? e->cap : 64;
					char *np;

					while (nc < need)
						nc *= 2;
					np = realloc(*e->bufp, nc);
					if (np == NULL)
						break; /* out of memory: drop */
					*e->bufp = np;
					e->cap = nc;
				}
				memcpy(*e->bufp + *e->sizep, scratch, (size_t)r);
				*e->sizep += (size_t)r;
				(*e->bufp)[*e->sizep] = '\0';
				continue;
			}
			if (r == 0) {
				/* write end closed: release the entry */
				__syscall1(SYS_close, e->pipe_rd);
				e->used = 0;
				ms_live--;
				if (ms_live == 0 && ms_have_old) {
					sigaction(SIGIO, &ms_old_sa, NULL);
					ms_have_old = 0;
				}
			}
			break;
		}
	}
}

static void ms_handler(int sig)
{
	int saved = errno;

	(void)sig;
	ms_drain();
	errno = saved;
}

/* ------------------------------------------------------------------ */

FILE *fmemopen(void *buf, size_t size, const char *mode)
{
	int append = 0, binary = 0;
	int flags = mem_mode(mode, &append, &binary);

	if (flags < 0) {
		errno = EINVAL;
		return NULL;
	}

	char *b = buf;
	int own = 0;
	int fd = -1;

	if (b == NULL) {
		b = malloc(size != 0 ? size : 1);
		if (b == NULL) {
			errno = ENOMEM;
			return NULL;
		}
		memset(b, 0, size);
		own = 1; /* fclose() releases it */
	}

	if ((flags & _C23_F_WRITE) == 0) {
		/* Pure read mode: reads are served from the user buffer
		 * (rpos/rend below); refilling must be a clean end-of-file,
		 * so the LOCKED refill path (fill_buf reads f->fd) gets a
		 * descriptor that always reads 0 bytes instead of the failing
		 * fd -1. */
		fd = (int)__syscall_ret(__syscall4(SYS_openat,
			 (long)AT_FDCWD, (long)"/dev/null", (long)O_RDONLY, 0L));
		if (fd < 0) {
			if (own)
				free(b);
			return NULL; /* errno from open(2) */
		}
	} /* write mode: fd -1, fileno() fails, nothing to flush to */

	FILE *f = __c23_file_alloc(fd, flags & _C23_F_READ,
				   flags & _C23_F_WRITE, append);

	if (f == NULL) {
		if (fd >= 0)
			__syscall1(SYS_close, (long)fd);
		if (own)
			free(b);
		return NULL; /* errno = ENOMEM */
	}

	f->buf = (unsigned char *)b;
	f->bufsize = size;
	if (own)
		f->flags |= _C23_F_OWNBUF;

	if (flags & _C23_F_WRITE) {
		f->wpos = append ? strnlen(b, size) : 0;
		if (!append && !binary && size != 0)
			b[0] = '\0'; /* empty string invariant for "w" */
		f->last_op = 2;
	} else {
		f->rpos = 0;
		f->rend = size;
		f->last_op = 1;
	}
	return f;
}

FILE *open_memstream(char **bufp, size_t *sizep)
{
	if (bufp == NULL || sizep == NULL) {
		errno = EINVAL;
		return NULL;
	}

	/* Reclaim entries whose write end was already closed (their release
	 * only happens in the drain, which needs a signal to run). */
	ms_drain();

	int fds[2];

	if (__syscall_ret(__syscall2(SYS_pipe, (long)fds, 0L)) < 0)
		return NULL; /* errno from pipe(2) */

	/* The read end is drained from the SIGIO handler, so it must not
	 * block, and this process must own its async notification. */
	fcntl(fds[0], F_SETFL, O_NONBLOCK | O_ASYNC);
	fcntl(fds[0], F_SETOWN, getpid());

	char *buf = malloc(MEMSTREAM_CAP);

	if (buf == NULL) {
		errno = ENOMEM;
		goto fail_fds;
	}
	buf[0] = '\0'; /* NUL-terminated before the first flush */
	*bufp = buf;
	*sizep = 0;

	/* Grow the table dynamically: the number of concurrent memory
	 * streams is limited only by descriptors and memory. */
	if (ms_live == ms_cap) {
		int ncap = ms_cap != 0 ? ms_cap * 2 : MEMSTREAM_INIT;
		struct memstream *nt = realloc(ms_tab,
				(size_t)ncap * sizeof *nt);

		if (nt == NULL)
			goto fail_buf;
		ms_tab = nt;
		ms_cap = ncap;
	}
	struct memstream *e = &ms_tab[ms_live];

	int installed_sa = 0;

	if (ms_live == 0) {
		struct sigaction sa, old;
		struct sigaction *oldp = ms_have_old ? NULL : &old;

		memset(&sa, 0, sizeof sa);
		sa.sa_handler = ms_handler;
		sigemptyset(&sa.sa_mask);
		sa.sa_flags = 0;
		if (sigaction(SIGIO, &sa, oldp) != 0)
			goto fail_buf;
		if (oldp != NULL) {
			ms_old_sa = old;
			ms_have_old = 1;
		}
		installed_sa = 1;
	}

	/* The stream object comes last: every earlier failure leaves no
	 * stream behind to clean up. */
	FILE *stream = __c23_file_alloc(fds[1], 0, 1, 0);

	if (stream == NULL) {
		errno = ENOMEM;
		goto fail_sa;
	}

	e->f = stream;
	e->pipe_rd = fds[0];
	e->bufp = bufp;
	e->sizep = sizep;
	e->cap = MEMSTREAM_CAP;
	e->used = 1;
	ms_live++;

	/* The stream writes into its private staging buffer and flush_buf()
	 * sends it to the pipe. */
	stream->last_op = 2;
	return stream;

fail_sa:
	if (installed_sa && ms_have_old) {
		sigaction(SIGIO, &ms_old_sa, NULL);
		ms_have_old = 0;
	}
fail_buf:
	free(buf);
	*bufp = NULL;
	*sizep = 0;
fail_fds:
	close(fds[0]);
	close(fds[1]);
	return NULL;
}
