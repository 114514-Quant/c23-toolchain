/* stdio.c — stdio stream core and file operations. lean-c23 W2-LIBC-STDIO.
 *
 * Implements the LOCKED contract libc/src/internal/stdio_impl.h on top of the
 * raw syscalls of libc/src/internal/syscall.h: the three standard streams,
 * fopen/fclose/freopen, buffered byte and block I/O, positioning, indicators,
 * temporary files and the __c23_* hooks shared with the printf/scanf tasks
 * and called by exit().
 *
 * Design notes:
 *  - FILE objects are allocated dynamically (ELEC-783 LIBC-STDIO-DYN): every
 *    creation path (fopen, freopen, tmpfile here; fdopen, fmemopen,
 *    open_memstream, popen in libc/src/posix/stdio/) goes through
 *    __c23_file_alloc(), which mallocs one block holding the struct and a
 *    BUFSIZ library buffer and links the stream into the single open list.
 *    The number of concurrently open streams is therefore limited only by
 *    the descriptor limit and memory; FOPEN_MAX stays the guaranteed
 *    minimum, not an upper bound.  fclose() frees the block (and an
 *    fmemopen-owned buffer).  The three standard streams remain static
 *    objects and are never freed.
 *  - Open streams are chained through `next` (statically
 *    stdin -> stdout -> stderr) for fflush(NULL) and __c23_flush_all().
 *  - `offset` is the file position of buf[0]. While reading, the logical
 *    position is offset + rpos and the kernel descriptor sits at
 *    offset + rend; while writing the logical position is offset + wpos and
 *    the descriptor sits at offset. Switching directions repositions the
 *    descriptor so both invariants hold.
 *  - ungetc pushback lives in the FILE itself (LIFO, up to 8 bytes) and
 *    never moves the kernel position; every successful positioning call
 *    discards it.
 *  - stdout is fully buffered and flushed at exit through __c23_flush_all()
 *    (the "line buffered when a terminal" rule is simplified as permitted by
 *    the task); stderr is unbuffered.
 *  - Every stream carries a recursive lock (the lock_* fields of struct
 *    _c23_FILE, PH2-LIBC-REENTRANT-STDIO).  Each public entry point takes it
 *    for the duration of the call, so concurrent operations on one stream
 *    serialise instead of corrupting the buffer; flockfile/funlockfile/
 *    ftrylockfile expose it and the *_unlocked variants skip it.  While the
 *    program is still single-threaded (__c23_threads_started == 0, see
 *    PTHREAD-CORE) the lock is a few plain stores, so sequential code pays
 *    no futex traffic.
 */

#include "../internal/atomic.h"
#include "../internal/thread.h"

#include <stdio.h>
#include <stdlib.h> /* malloc, free */
#include <string.h>
#include <errno.h>
#include "../internal/stdio_impl.h"
#include "../internal/syscall.h"

/* Internal flag: this stream object holds an open stream. */
#define _C23_F_OPEN 64

/* Linux x86-64 open(2) flags (no <fcntl.h> in the freestanding headers). */
#define _C23_O_RDONLY 0
#define _C23_O_WRONLY 1
#define _C23_O_RDWR 2
#define _C23_O_CREAT 0100
#define _C23_O_EXCL 0200
#define _C23_O_TRUNC 01000
#define _C23_O_APPEND 02000

static struct _c23_FILE _c23_stderr_obj = {
	.fd = 2, .flags = _C23_F_WRITE | _C23_F_OPEN, .bufmode = _IONBF,
	.next = NULL,
};
static struct _c23_FILE _c23_stdout_obj = {
	.fd = 1, .flags = _C23_F_WRITE | _C23_F_OPEN, .bufmode = _IOFBF,
	.next = &_c23_stderr_obj,
};
static struct _c23_FILE _c23_stdin_obj = {
	.fd = 0, .flags = _C23_F_READ | _C23_F_OPEN, .bufmode = _IOFBF,
	.next = &_c23_stdout_obj,
};
static struct _c23_FILE *_c23_open_head = &_c23_stdin_obj;

FILE *stdin = &_c23_stdin_obj;
FILE *stdout = &_c23_stdout_obj;
FILE *stderr = &_c23_stderr_obj;

/* ------------------------------------------------------------------ */
/* Recursive stream lock (flockfile/funlockfile/ftrylockfile)          */
/* ------------------------------------------------------------------ */

/* The lock lives in the FILE itself (lock_state/lock_waiters/lock_owner/
 * lock_count of struct _c23_FILE) and is all-zero when unlocked, so every
 * creation path — the static pool here, the memset pool of posix_stdio.c —
 * starts with a valid unlocked lock.  The mechanism mirrors the recursive
 * mutex of libc/src/thread/sync/mutex.c: CAS on the state word, futex sleep
 * with an approximate waiter count — built on the shared primitives of
 * internal/atomic.h and internal/thread.h, called not modified.
 *
 * Before __c23_threads_started is set (PTHREAD-CORE) the fast path uses
 * plain loads and stores only: one thread, so the state word is bookkeeping
 * and recursion is just count++.  The state word is maintained either way,
 * so a stream locked across the first pthread_create is honoured by the
 * new threads (they see state != 0 and sleep), while the owner keeps
 * recursing through the owner check. */

void __c23_file_lock(FILE *f)
{
	unsigned self = (unsigned)__c23_gettid();

	if (!__c23_threads_started) {
		if (f->lock_state == 0) {
			f->lock_state = 1;
			f->lock_owner = (int)self;
			f->lock_count = 1;
		} else {
			f->lock_count++;
		}
		return;
	}
	if (f->lock_state != 0 && f->lock_owner == (int)self) {
		f->lock_count++;
		return;
	}
	if (__a_cas(&f->lock_state, 0, 1) != 0) {
		__a_fetch_add(&f->lock_waiters, 1);
		while (__a_cas(&f->lock_state, 0, 1))
			__futex_wait(&f->lock_state, 1, 0);
		__a_fetch_add(&f->lock_waiters, -1);
	}
	f->lock_owner = (int)self;
	f->lock_count = 1;
}

int __c23_file_trylock(FILE *f)
{
	unsigned self = (unsigned)__c23_gettid();

	if (!__c23_threads_started) {
		if (f->lock_state == 0) {
			f->lock_state = 1;
			f->lock_owner = (int)self;
			f->lock_count = 1;
		} else {
			f->lock_count++;
		}
		return 0;
	}
	if (f->lock_state != 0 && f->lock_owner == (int)self) {
		f->lock_count++;
		return 0;
	}
	if (__a_cas(&f->lock_state, 0, 1) != 0)
		return EBUSY;
	f->lock_owner = (int)self;
	f->lock_count = 1;
	return 0;
}

void __c23_file_unlock(FILE *f)
{
	if (--f->lock_count > 0)
		return;
	f->lock_owner = 0;
	if (!__c23_threads_started) {
		f->lock_state = 0;
		return;
	}
	__a_store(&f->lock_state, 0);
	if (f->lock_waiters != 0)
		__futex_wake(&f->lock_state, 1);
}

/* The pool of slots and the open list are shared by concurrent
 * fopen/freopen/fclose/tmpfile; this dummy stream's lock guards them. */
static struct _c23_FILE _c23_pool_guard;

void flockfile(FILE *f)
{
	__c23_file_lock(f);
}

int ftrylockfile(FILE *f)
{
	return __c23_file_trylock(f);
}

void funlockfile(FILE *f)
{
	__c23_file_unlock(f);
}

static int is_open(FILE *f)
{
	return f != NULL && (f->flags & _C23_F_OPEN) != 0;
}

static int is_std_stream(FILE *f)
{
	return f == (FILE *)&_c23_stdin_obj || f == (FILE *)&_c23_stdout_obj
	    || f == (FILE *)&_c23_stderr_obj;
}

/* The library buffer of a stream whose buffer the library owns:
 * dynamically allocated streams carry it inside the malloc block (right
 * after the struct, 16-byte aligned); the static standard streams get a
 * malloc'd one (flagged _C23_F_OWNBUF and freed by fclose). */
static unsigned char *lib_buf(FILE *f)
{
	if (is_std_stream(f))
		return malloc(BUFSIZ);
	return (unsigned char *)f + ((sizeof *f + 15ul) & ~(size_t)15ul);
}

/* Give a buffered stream its library buffer.  Dynamically allocated streams
 * carry theirs inside the allocation block (assigned lazily here); the
 * static standard streams get a malloc'd one (freed by fclose). */
static void ensure_buf(FILE *f)
{
	if (f->buf == NULL && f->bufmode != _IONBF) {
		f->buf = lib_buf(f);
		if (f->buf == NULL) {
			/* Out of memory: degrade to unbuffered rather than fail. */
			f->bufmode = _IONBF;
			return;
		}
		f->bufsize = BUFSIZ;
		if (is_std_stream(f))
			f->flags |= _C23_F_OWNBUF;
	}
}

/* Raw syscalls with the C error convention (errno + -1) of __syscall_ret. */
static long sys_open(const char *path, int flags, int mode)
{
	return __syscall_ret(__syscall3(SYS_open, (long)path, flags, mode));
}

static long sys_read(int fd, void *buf, unsigned long n)
{
	return __syscall_ret(__syscall3(SYS_read, fd, (long)buf, (long)n));
}

static long sys_write(int fd, const void *buf, unsigned long n)
{
	return __syscall_ret(__syscall3(SYS_write, fd, (long)buf, (long)n));
}

static long sys_lseek(int fd, long off, int whence)
{
	return __syscall_ret(__syscall3(SYS_lseek, fd, off, whence));
}

static long sys_close(int fd)
{
	return __syscall_ret(__syscall1(SYS_close, fd));
}

/* Write out any pending buffered data. 0 on success, -1 on error. */
static int flush_buf(FILE *f)
{
	size_t done = 0;

	if (f->wpos == 0)
		return 0;
	if (f->flags & _C23_F_APPEND) {
		/* O_APPEND writes land at the end of the file, not at the
		 * descriptor position a seek may have left behind. */
		long end = sys_lseek(f->fd, 0, SEEK_END);

		if (end < 0) {
			f->flags |= _C23_F_ERR;
			return -1;
		}
		f->offset = end;
	}
	while (done < f->wpos) {
		long r = sys_write(f->fd, f->buf + done, f->wpos - done);

		if (r <= 0) {
			f->flags |= _C23_F_ERR;
			return -1;
		}
		done += (size_t)r;
	}
	f->offset += (long long)f->wpos;
	f->wpos = 0;
	return 0;
}

/* Prepare a read: flush a pending write and drop the stale read buffer. */
static int begin_read(FILE *f)
{
	if (f->last_op == 2) {
		if (flush_buf(f) != 0)
			return -1;
		f->rpos = f->rend = 0;
	}
	f->last_op = 1;
	return 0;
}

/* Prepare a write: reposition the descriptor to the logical position. */
static int begin_write(FILE *f)
{
	if (f->last_op == 1) {
		long long p = f->offset + (long long)f->rpos;

		if (f->rpos < f->rend) {
			if (sys_lseek(f->fd, (long)p, SEEK_SET) < 0) {
				f->flags |= _C23_F_ERR;
				return -1;
			}
		}
		f->offset = p;
		f->rpos = f->rend = 0;
		f->nungot = 0;
	}
	f->last_op = 2;
	return 0;
}

/* Refill the read buffer from the descriptor. -1 on end-of-file or error. */
static int fill_buf(FILE *f)
{
	long r = sys_read(f->fd, f->buf, f->bufsize);

	if (r == 0) {
		f->flags |= _C23_F_EOF;
		return -1;
	}
	if (r < 0) {
		f->flags |= _C23_F_ERR;
		return -1;
	}
	f->rpos = 0;
	f->rend = (size_t)r;
	return 0;
}

/* Read one byte straight from the descriptor: the unbuffered fallback used
 * when bufmode is _IONBF or the buffer could not be allocated. */
static int read_unbuffered(FILE *f)
{
	unsigned char c;
	long r = sys_read(f->fd, &c, 1);

	if (r == 0) {
		f->flags |= _C23_F_EOF;
		return EOF;
	}
	if (r < 0) {
		f->flags |= _C23_F_ERR;
		return EOF;
	}
	f->offset += 1;
	return c;
}

/* Write n bytes straight to the descriptor: the unbuffered fallback used
 * when bufmode is _IONBF or the buffer could not be allocated. */
static size_t write_unbuffered(FILE *f, const unsigned char *src, size_t n)
{
	size_t done = 0;

	while (done < n) {
		long r = sys_write(f->fd, src + done, n - done);

		if (r <= 0) {
			f->flags |= _C23_F_ERR;
			break;
		}
		done += (size_t)r;
		f->offset += r;
	}
	return done;
}

/* ------------------------------------------------------------------ */
/* Unlocked operation bodies                                           */
/* ------------------------------------------------------------------ */

/* These do the actual work with no locking of their own.  The public
 * entry points wrap them in the stream lock; the contract hooks wrap
 * them for the printf/scanf tasks (one lock per emitted chunk / per
 * fetched character); the *_unlocked functions call them directly. */

static int fgetc_impl(FILE *f)
{
	if (!is_open(f) || !(f->flags & _C23_F_READ)) {
		if (f)
			f->flags |= _C23_F_ERR;
		return EOF;
	}
	if (f->nungot > 0)
		return f->ungot[--f->nungot];
	if (f->flags & _C23_F_EOF)
		return EOF;
	if (begin_read(f) != 0)
		return EOF;
	if (f->bufmode == _IONBF)
		return read_unbuffered(f);
	ensure_buf(f);
	if (f->buf == NULL)
		return read_unbuffered(f);
	if (f->rpos >= f->rend && fill_buf(f) != 0)
		return EOF;
	return f->buf[f->rpos++];
}

static int ungetc_impl(int c, FILE *f)
{
	if (!is_open(f) || c == EOF || !(f->flags & _C23_F_READ))
		return EOF;
	if (f->nungot >= (int)sizeof f->ungot)
		return EOF;
	f->ungot[f->nungot++] = (unsigned char)c;
	f->flags &= ~_C23_F_EOF;
	return (unsigned char)c;
}

static size_t fwrite_impl(FILE *f, const void *p, size_t n)
{
	const unsigned char *src = p;
	size_t done = 0;

	if (!is_open(f) || !(f->flags & _C23_F_WRITE)) {
		if (f)
			f->flags |= _C23_F_ERR;
		return 0;
	}
	if (n == 0)
		return 0;
	if (begin_write(f) != 0)
		return 0;
	if (f->bufmode == _IONBF)
		return write_unbuffered(f, src, n);
	ensure_buf(f);
	if (f->buf == NULL)
		return write_unbuffered(f, src, n);
	while (done < n) {
		size_t chunk;

		if (f->wpos == f->bufsize && flush_buf(f) != 0)
			break;
		chunk = f->bufsize - f->wpos;
		if (chunk > n - done)
			chunk = n - done;
		memcpy(f->buf + f->wpos, src + done, chunk);
		f->wpos += chunk;
		done += chunk;
		if (f->bufmode == _IOLBF &&
		    memchr(src + done - chunk, '\n', chunk) != NULL &&
		    flush_buf(f) != 0)
			break;
	}
	return done;
}

/* ------------------------------------------------------------------ */
/* Contract hooks (stdio_impl.h) — locked at operation granularity     */
/* ------------------------------------------------------------------ */

/* printf/scanf reach the stream through these, so each emitted chunk or
 * fetched character is protected against concurrent access.  A whole
 * fprintf/fscanf call is atomic only when the caller holds flockfile()
 * (or when it emits as one chunk); the printf task's stream_out calls
 * one chunk at a time and is outside the files of this task. */

int __c23_fgetc(FILE *f)
{
	int r;

	__c23_file_lock(f);
	r = fgetc_impl(f);
	__c23_file_unlock(f);
	return r;
}

int __c23_fungetc(int c, FILE *f)
{
	int r;

	__c23_file_lock(f);
	r = ungetc_impl(c, f);
	__c23_file_unlock(f);
	return r;
}

size_t __c23_fwrite_bytes(FILE *f, const void *p, size_t n)
{
	size_t r;

	__c23_file_lock(f);
	r = fwrite_impl(f, p, n);
	__c23_file_unlock(f);
	return r;
}

int __c23_flush_all(void)
{
	int rc = 0;
	FILE *f = _c23_open_head;

	/* Walk the single open list: every creation path links its stream
	 * here, so fflush(NULL) and exit() cover all of them. */
	while (f != NULL) {
		FILE *next;

		__c23_file_lock(f);
		next = f->next;
		if ((f->flags & _C23_F_OPEN) && f->wpos > 0 && flush_buf(f) != 0)
			rc = -1;
		__c23_file_unlock(f);
		f = next;
	}
	return rc;
}

/* ------------------------------------------------------------------ */
/* Stream creation and teardown                                        */
/* ------------------------------------------------------------------ */

/* Parse a fopen mode string. Returns the open(2) flags, or -1 if invalid;
 * *readable/*writable/*append describe the resulting stream. */
static int parse_mode(const char *mode, int *readable, int *writable, int *append)
{
	int base;
	int plus = 0;
	int excl = 0;
	int acc;
	const char *m;

	if (mode == NULL)
		return -1;
	switch (mode[0]) {
	case 'r':
		base = _C23_O_RDONLY;
		break;
	case 'w':
		base = _C23_O_WRONLY | _C23_O_CREAT | _C23_O_TRUNC;
		break;
	case 'a':
		base = _C23_O_WRONLY | _C23_O_CREAT | _C23_O_APPEND;
		break;
	default:
		return -1;
	}
	for (m = mode + 1; *m != '\0'; m++) {
		if (*m == '+')
			plus = 1;
		else if (*m == 'b')
			; /* binary: the only supported kind of stream */
		else if (*m == 'x')
			excl = 1;
		else
			return -1;
	}
	if (plus)
		base = (base & ~_C23_O_WRONLY) | _C23_O_RDWR;
	if (excl)
		base |= _C23_O_EXCL;
	acc = base & 3;
	*readable = (acc == _C23_O_RDONLY || acc == _C23_O_RDWR);
	*writable = (acc == _C23_O_WRONLY || acc == _C23_O_RDWR);
	*append = (base & _C23_O_APPEND) != 0;
	return base;
}

/* Allocate a stream object for a freshly opened descriptor: one malloc block
 * holds the struct and its default BUFSIZ library buffer (the buffer starts
 * right after the struct, 16-byte aligned).  Returns NULL with errno set to
 * ENOMEM if the allocation fails; the caller then still owns the descriptor
 * and must close it.  Shared by every stream-creation path, including the
 * POSIX ones (fdopen, fmemopen, popen). */
FILE *__c23_file_alloc(int fd, int readable, int writable, int append)
{
	FILE *f = malloc(sizeof *f + 15 + BUFSIZ);

	if (f == NULL) {
		errno = ENOMEM;
		return NULL;
	}
	memset(f, 0, sizeof *f);
	f->fd = fd;
	f->flags = _C23_F_OPEN
	         | (readable ? _C23_F_READ : 0)
	         | (writable ? _C23_F_WRITE : 0)
	         | (append ? _C23_F_APPEND : 0);
	f->bufmode = _IOFBF;
	f->next = NULL;
	/* Linking into the open list is the shared mutable state. */
	__c23_file_lock(&_c23_pool_guard);
	f->next = _c23_open_head;
	_c23_open_head = f;
	__c23_file_unlock(&_c23_pool_guard);
	return f;
}

FILE *fopen(const char * restrict filename, const char * restrict mode)
{
	int rd, wr, ap;
	int oflags = parse_mode(mode, &rd, &wr, &ap);
	long fd;
	FILE *f;

	if (oflags < 0) {
		errno = EINVAL;
		return NULL;
	}
	fd = sys_open(filename, oflags, 0666);
	if (fd < 0)
		return NULL; /* open(2) errno passthrough */
	f = __c23_file_alloc((int)fd, rd, wr, ap);
	if (f == NULL) {
		sys_close((int)fd);
		return NULL; /* errno = ENOMEM */
	}
	if (ap && !rd) {
		/* "a" starts positioned at end-of-file; "a+" reads from the
		 * beginning and only writes are forced to the end. */
		long end = sys_lseek(f->fd, 0, SEEK_END);

		if (end >= 0)
			f->offset = end;
	}
	return f;
}
FILE *freopen(const char * restrict filename, const char * restrict mode,
              FILE * restrict stream)
{
	int rd, wr, ap;
	int oflags;
	long fd;
	FILE *p;

	if (stream == NULL || !(stream->flags & _C23_F_OPEN))
		return NULL;
	__c23_file_lock(stream);
	if (filename == NULL) {
		/* Mode change on the same file is not supported. */
		stream->flags |= _C23_F_ERR;
		__c23_file_unlock(stream);
		return NULL;
	}
	oflags = parse_mode(mode, &rd, &wr, &ap);
	if (oflags < 0) {
		errno = EINVAL;
		__c23_file_unlock(stream);
		return NULL;
	}
	/* Flush and close the old association.  On failure the stream is
	 * unlinked and left closed: its object is not freed, because the
	 * caller still owns the FILE pointer and a later fclose() simply
	 * returns EOF. */
	if (flush_buf(stream) != 0)
		stream->flags |= _C23_F_ERR;
	sys_close(stream->fd);
	stream->fd = -1;
	stream->flags &= ~_C23_F_OPEN;
	/* Detach from the open list while holding the pool guard. */
	__c23_file_lock(&_c23_pool_guard);
	if (_c23_open_head == stream) {
		_c23_open_head = stream->next;
	} else {
		for (p = _c23_open_head; p != NULL; p = p->next) {
			if (p->next == stream) {
				p->next = stream->next;
				break;
			}
		}
	}
	__c23_file_unlock(&_c23_pool_guard);
	stream->next = NULL;

	fd = sys_open(filename, oflags, 0666);
	if (fd < 0) {
		__c23_file_unlock(stream);
		return NULL;
	}
	if ((stream->flags & _C23_F_OWNBUF) != 0)
		free(stream->buf);
	stream->fd = (int)fd;
	stream->flags = _C23_F_OPEN
	              | (rd ? _C23_F_READ : 0)
	              | (wr ? _C23_F_WRITE : 0)
	              | (ap ? _C23_F_APPEND : 0);
	stream->buf = NULL;
	stream->bufsize = 0;
	stream->rpos = stream->rend = stream->wpos = 0;
	stream->last_op = 0;
	stream->nungot = 0;
	stream->offset = 0;
	if (ap && !rd) {
		long end = sys_lseek(stream->fd, 0, SEEK_END);

		if (end >= 0)
			stream->offset = end;
	}
	__c23_file_lock(&_c23_pool_guard);
	stream->next = _c23_open_head;
	_c23_open_head = stream;
	__c23_file_unlock(&_c23_pool_guard);
	__c23_file_unlock(stream);
	return stream;
}

int fclose(FILE *stream)
{
	FILE *p;
	int rc = 0;
	int own;
	unsigned char *buf;

	if (stream == NULL || (stream->flags & _C23_F_OPEN) == 0)
		return EOF;
	__c23_file_lock(stream);
	if ((stream->flags & _C23_F_OPEN) == 0) {
		__c23_file_unlock(stream);
		return EOF;
	}
	if (flush_buf(stream) != 0)
		rc = EOF;
	if (sys_close(stream->fd) < 0)
		rc = EOF;
	own = (stream->flags & _C23_F_OWNBUF) != 0;
	buf = stream->buf;
	stream->flags = 0;
	stream->fd = -1;
	stream->buf = NULL;
	stream->bufsize = 0;
	/* Unlinking from the open list touches shared state; it must happen
	 * while stream->next still links to the rest of the list. */
	__c23_file_lock(&_c23_pool_guard);
	if (_c23_open_head == stream) {
		_c23_open_head = stream->next;
	} else {
		for (p = _c23_open_head; p != NULL; p = p->next) {
			if (p->next == stream) {
				p->next = stream->next;
				break;
			}
		}
	}
	__c23_file_unlock(&_c23_pool_guard);
	stream->next = NULL;
	stream->rpos = stream->rend = stream->wpos = 0;
	stream->last_op = 0;
	stream->nungot = 0;
	__c23_file_unlock(stream);
	/* Heap-allocated stream objects free themselves; the static
	 * standard streams only release a setvbuf-allocated buffer. */
	if (own)
		free(buf);
	if (!is_std_stream(stream))
		free(stream);
	return rc;
}

/* ------------------------------------------------------------------ */
/* Buffering                                                           */
/* ------------------------------------------------------------------ */

int setvbuf(FILE * restrict stream, char * restrict buf, int mode, size_t size)
{
	if (!is_open(stream))
		return -1;
	__c23_file_lock(stream);
	if (!is_open(stream)) {
		__c23_file_unlock(stream);
		return -1;
	}
	if (mode != _IOFBF && mode != _IOLBF && mode != _IONBF) {
		__c23_file_unlock(stream);
		return -1;
	}
	if (stream->wpos > 0 || stream->rpos < stream->rend) {
		/* Already used: flush/discard, then switch (C leaves this
		 * undefined; being lenient keeps setbuf-after-use harmless). */
		if (flush_buf(stream) != 0) {
			__c23_file_unlock(stream);
			return -1;
		}
		stream->rpos = stream->rend = 0;
	}
	stream->bufmode = mode;
	if (stream->flags & _C23_F_OWNBUF) {
		free(stream->buf);
		stream->flags &= ~_C23_F_OWNBUF;
	}
	if (mode == _IONBF) {
		stream->buf = NULL;
		stream->bufsize = 0;
	} else {
		if (buf != NULL) {
			stream->buf = (unsigned char *)buf;
			stream->bufsize = size != 0 ? size : BUFSIZ;
		} else {
			stream->buf = lib_buf(stream);
			stream->bufsize = BUFSIZ;
			if (is_std_stream(stream))
				stream->flags |= _C23_F_OWNBUF;
		}
	}
	__c23_file_unlock(stream);
	return 0;
}

void setbuf(FILE * restrict stream, char * restrict buf)
{
	if (buf != NULL)
		setvbuf(stream, buf, _IOFBF, BUFSIZ);
	else
		setvbuf(stream, NULL, _IONBF, 0);
}

/* ------------------------------------------------------------------ */
/* Character and block input/output                                    */
/* ------------------------------------------------------------------ */

int fgetc(FILE *stream)
{
	int r;

	__c23_file_lock(stream);
	r = fgetc_impl(stream);
	__c23_file_unlock(stream);
	return r;
}

int getc(FILE *stream)
{
	return fgetc(stream);
}

int getchar(void)
{
	return fgetc(stdin);
}

int getc_unlocked(FILE *stream)
{
	return fgetc_impl(stream);
}

int getchar_unlocked(void)
{
	return fgetc_impl(stdin);
}

int ungetc(int c, FILE *stream)
{
	return __c23_fungetc(c, stream);
}

size_t fread(void * restrict ptr, size_t size, size_t nmemb,
             FILE * restrict stream)
{
	unsigned char *dst = ptr;
	size_t total;
	size_t done = 0;

	if (stream == NULL || size == 0 || nmemb == 0)
		return 0;
	__c23_file_lock(stream);
	if (!(stream->flags & _C23_F_READ)) {
		stream->flags |= _C23_F_ERR;
		__c23_file_unlock(stream);
		return 0;
	}
	total = size * nmemb;
	/* Pushback is returned first (LIFO). */
	while (done < total && stream->nungot > 0)
		dst[done++] = stream->ungot[--stream->nungot];
	if (done < total && !(stream->flags & _C23_F_EOF)) {
		if (begin_read(stream) != 0) {
			__c23_file_unlock(stream);
			return done / size;
		}
		ensure_buf(stream);
		if (stream->bufmode == _IONBF || stream->buf == NULL) {
			while (done < total) {
				long r = sys_read(stream->fd, dst + done,
				                  total - done);

				if (r == 0) {
					stream->flags |= _C23_F_EOF;
					break;
				}
				if (r < 0) {
					stream->flags |= _C23_F_ERR;
					break;
				}
				done += (size_t)r;
				stream->offset += r;
			}
		} else {
			while (done < total) {
				size_t avail, chunk;

				if (stream->rpos >= stream->rend &&
				    fill_buf(stream) != 0)
					break;
				avail = stream->rend - stream->rpos;
				chunk = total - done;
				if (chunk > avail)
					chunk = avail;
				memcpy(dst + done, stream->buf + stream->rpos,
				       chunk);
				stream->rpos += chunk;
				done += chunk;
			}
		}
	}
	/* Partial trailing elements are consumed but do not count. */
	__c23_file_unlock(stream);
	return done / size;
}

int fputc(int c, FILE *stream)
{
	unsigned char b = (unsigned char)c;
	int r;

	__c23_file_lock(stream);
	if (fwrite_impl(stream, &b, 1) != 1)
		r = EOF;
	else
		r = (int)b;
	__c23_file_unlock(stream);
	return r;
}

int putc(int c, FILE *stream)
{
	return fputc(c, stream);
}

int putchar(int c)
{
	return fputc(c, stdout);
}

int putc_unlocked(int c, FILE *stream)
{
	unsigned char b = (unsigned char)c;

	if (fwrite_impl(stream, &b, 1) != 1)
		return EOF;
	return (int)b;
}

int putchar_unlocked(int c)
{
	return putc_unlocked(c, stdout);
}

size_t fwrite(const void * restrict ptr, size_t size, size_t nmemb,
              FILE * restrict stream)
{
	size_t total;
	size_t n;

	if (stream == NULL || size == 0 || nmemb == 0)
		return 0;
	total = size * nmemb;
	__c23_file_lock(stream);
	n = fwrite_impl(stream, ptr, total);
	__c23_file_unlock(stream);
	return n / size;
}

int fputs(const char * restrict s, FILE * restrict stream)
{
	size_t len = strlen(s);
	int r;

	if (len == 0)
		return 0;
	__c23_file_lock(stream);
	if (fwrite_impl(stream, s, len) != len)
		r = EOF;
	else
		r = (int)len;
	__c23_file_unlock(stream);
	return r;
}

int puts(const char *s)
{
	size_t len = strlen(s);
	int r = (int)len + 1;

	__c23_file_lock(stdout);
	if (fwrite_impl(stdout, s, len) != len)
		r = EOF;
	else if (fwrite_impl(stdout, "\n", 1) != 1)
		r = EOF;
	__c23_file_unlock(stdout);
	return r;
}

char *fgets(char * restrict s, int n, FILE * restrict stream)
{
	int i = 0;

	if (s == NULL || n <= 0 || !is_open(stream))
		return NULL;
	__c23_file_lock(stream);
	while (i < n - 1) {
		int c = fgetc_impl(stream);

		if (c == EOF) {
			if (i == 0) {
				__c23_file_unlock(stream);
				return NULL;
			}
			break;
		}
		s[i++] = (char)c;
		if (c == '\n')
			break;
	}
	s[i] = '\0';
	__c23_file_unlock(stream);
	return s;
}

/* ------------------------------------------------------------------ */
/* Positioning                                                         */
/* ------------------------------------------------------------------ */

int fseek(FILE *stream, long offset, int whence)
{
	long long target;

	if (!is_open(stream))
		return -1;
	__c23_file_lock(stream);
	if (flush_buf(stream) != 0) {
		__c23_file_unlock(stream);
		return -1;
	}
	if (whence == SEEK_SET) {
		target = offset;
	} else if (whence == SEEK_CUR) {
		target = stream->offset
		       + (stream->last_op == 2 ? (long long)stream->wpos
		                               : (long long)stream->rpos)
		       + offset;
	} else if (whence == SEEK_END) {
		long end = sys_lseek(stream->fd, 0, SEEK_END);

		if (end < 0) {
			stream->flags |= _C23_F_ERR;
			__c23_file_unlock(stream);
			return -1;
		}
		target = (long long)end + offset;
	} else {
		stream->flags |= _C23_F_ERR;
		__c23_file_unlock(stream);
		return -1;
	}
	if (sys_lseek(stream->fd, (long)target, SEEK_SET) < 0) {
		stream->flags |= _C23_F_ERR;
		__c23_file_unlock(stream);
		return -1;
	}
	stream->offset = target;
	stream->rpos = stream->rend = 0;
	stream->wpos = 0;
	stream->nungot = 0;
	stream->flags &= ~_C23_F_EOF;
	stream->last_op = 0;
	__c23_file_unlock(stream);
	return 0;
}

long ftell(FILE *stream)
{
	long p;

	if (!is_open(stream))
		return -1;
	__c23_file_lock(stream);
	p = stream->offset
	  + (stream->last_op == 2 ? (long long)stream->wpos
	                          : (long long)stream->rpos);
	__c23_file_unlock(stream);
	return p;
}

void rewind(FILE *stream)
{
	if (!is_open(stream))
		return;
	__c23_file_lock(stream);
	fseek(stream, 0, SEEK_SET);
	stream->flags &= ~(_C23_F_EOF | _C23_F_ERR);
	__c23_file_unlock(stream);
}

int fgetpos(FILE * restrict stream, fpos_t * restrict pos)
{
	long p;

	if (!is_open(stream) || pos == NULL)
		return -1;
	__c23_file_lock(stream);
	p = stream->offset
	  + (stream->last_op == 2 ? (long long)stream->wpos
	                          : (long long)stream->rpos);
	__c23_file_unlock(stream);
	if (p < 0)
		return -1;
	*pos = p;
	return 0;
}

int fsetpos(FILE *stream, const fpos_t *pos)
{
	if (!is_open(stream) || pos == NULL)
		return -1;
	return fseek(stream, (long)*pos, SEEK_SET);
}

/* ------------------------------------------------------------------ */
/* Indicators and flushing                                             */
/* ------------------------------------------------------------------ */

void clearerr(FILE *stream)
{
	if (stream == NULL)
		return;
	__c23_file_lock(stream);
	stream->flags &= ~(_C23_F_EOF | _C23_F_ERR);
	__c23_file_unlock(stream);
}

int feof(FILE *stream)
{
	int r;

	if (stream == NULL)
		return 0;
	__c23_file_lock(stream);
	r = (stream->flags & _C23_F_EOF) != 0;
	__c23_file_unlock(stream);
	return r;
}

int ferror(FILE *stream)
{
	int r;

	if (stream == NULL)
		return 0;
	__c23_file_lock(stream);
	r = (stream->flags & _C23_F_ERR) != 0;
	__c23_file_unlock(stream);
	return r;
}

/* Flush one stream: write out pending data; for an input stream with unread
 * buffered data, seek the descriptor back to the logical position. */
static int flush_stream(FILE *f)
{
	if (f->wpos > 0)
		return flush_buf(f);
	if (f->last_op == 1 && f->rpos < f->rend) {
		long long p = f->offset + (long long)f->rpos;

		if (sys_lseek(f->fd, (long)p, SEEK_SET) < 0) {
			f->flags |= _C23_F_ERR;
			return -1;
		}
		f->offset = p;
		f->rpos = f->rend = 0;
	}
	return 0;
}

int fflush(FILE *stream)
{
	if (stream == NULL)
		return __c23_flush_all() == 0 ? 0 : EOF;
	if (!is_open(stream))
		return EOF;
	__c23_file_lock(stream);
	if (flush_stream(stream) == 0) {
		__c23_file_unlock(stream);
		return 0;
	}
	__c23_file_unlock(stream);
	return EOF;
}

/* ------------------------------------------------------------------ */
/* File names and temporary files                                      */
/* ------------------------------------------------------------------ */

int remove(const char *filename)
{
	long r = __syscall1(SYS_unlink, (long)filename);

	if (r == -EISDIR)
		r = __syscall1(SYS_rmdir, (long)filename);
	return __syscall_ret(r) < 0 ? -1 : 0;
}

int rename(const char *old, const char *new)
{
	return __syscall_ret(__syscall2(SYS_rename, (long)old, (long)new)) < 0
	       ? -1 : 0;
}

static unsigned long tmp_counter;

static char *utoa_fill(char *p, unsigned long v)
{
	char tmp[24];
	int n = 0;

	do {
		tmp[n++] = (char)('0' + (v % 10));
		v /= 10;
	} while (v != 0);
	while (n > 0)
		*p++ = tmp[--n];
	return p;
}

/* Build one candidate temporary name in dst; returns the length. */
static int tmpname(char *dst, char kind)
{
	char *p = dst;
	const char *pre = (kind == 't') ? "/tmp/c23t" : "/tmp/c23n";

	while (*pre != '\0')
		*p++ = *pre++;
	p = utoa_fill(p, (unsigned long)__syscall0(SYS_getpid));
	*p++ = '_';
	p = utoa_fill(p, (unsigned long)__a_fetch_add_l(
	    (volatile long *)&tmp_counter, 1));
	*p = '\0';
	return (int)(p - dst);
}

char *tmpnam(char *s)
{
	static char tmpnam_buf[L_tmpnam];
	char *dst = (s != NULL) ? s : tmpnam_buf;
	int attempt;

	for (attempt = 0; attempt < TMP_MAX; attempt++) {
		long fd;

		if (tmpname(dst, 'n') >= L_tmpnam)
			return NULL;
		/* The name must not exist. */
		fd = sys_open(dst, _C23_O_RDONLY, 0);
		if (fd < 0)
			return dst;
		sys_close(fd); /* don't leak one descriptor per candidate */
	}
	return NULL;
}

FILE *tmpfile(void)
{
	char path[L_tmpnam];
	int attempt;

	for (attempt = 0; attempt < TMP_MAX; attempt++) {
		long fd;

		if (tmpname(path, 't') >= L_tmpnam)
			return NULL;
		fd = sys_open(path, _C23_O_RDWR | _C23_O_CREAT | _C23_O_EXCL,
		              0600);
		if (fd >= 0) {
			/* Unlink now: the file disappears when the last
			 * descriptor is closed, as tmpfile requires. */
			__syscall1(SYS_unlink, (long)path);
			FILE *tf = __c23_file_alloc((int)fd, 1, 1, 0);
			if (!tf) {
				sys_close((int)fd);
				return NULL;
			}
			return tf;
		}
	}
	return NULL;
}

/* ------------------------------------------------------------------ */
/* Error reporting                                                     */
/* ------------------------------------------------------------------ */

void perror(const char *s)
{
	const char *msg = strerror(errno);

	__c23_file_lock(stderr);
	if (s != NULL && s[0] != '\0') {
		fwrite_impl(stderr, s, strlen(s));
		fwrite_impl(stderr, ": ", 2);
	}
	fwrite_impl(stderr, msg, strlen(msg));
	fwrite_impl(stderr, "\n", 1);
	__c23_file_unlock(stderr);
}
