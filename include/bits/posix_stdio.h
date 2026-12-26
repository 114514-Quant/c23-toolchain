/* <bits/posix_stdio.h> — POSIX extensions of <stdio.h> (phase 2, ELEC-522).
 *
 * Declares the POSIX.1-2008/2024 stdio interfaces that are not part of ISO C:
 * file-descriptor interop (fileno, fdopen), wide-offset seeking (fseeko,
 * ftello), delimited line input (getline, getdelim), formatted output to a
 * file descriptor (dprintf, vdprintf), memory streams (fmemopen,
 * open_memstream), process pipes (popen, pclose) and the single-thread
 * recursive-lock stubs plus the *_unlocked fast paths.
 *
 * The declarations are guarded by __C23_POSIX_VISIBLE (bits/features.h) so
 * strict ISO modes without a feature-test macro do not see them.
 */

#ifndef _C23_BITS_POSIX_STDIO_H
#define _C23_BITS_POSIX_STDIO_H

#include <bits/features.h>
#if __C23_POSIX_VISIBLE

#include <stdio.h> /* FILE, size_t, va_list, stdin/stdout/stderr */

/* POSIX <sys/types.h> types, defined here until PH2-POSIX-UNISTD lands
 * <sys/types.h>.  Identical typedef redefinition is allowed (C11+), so the
 * later header can repeat these. */
#ifndef _C23_SSIZE_T_DEFINED
#define _C23_SSIZE_T_DEFINED
typedef long ssize_t; /* signed size used by read/write/getline */
#endif
#ifndef _OFF_T_DEFINED
#define _OFF_T_DEFINED
typedef long off_t; /* file offsets; x86_64 Linux off_t is 64-bit signed */
#endif

#ifndef _C23_BITS_POSIX_STDIO_DECLARED
#define _C23_BITS_POSIX_STDIO_DECLARED

/* --- file descriptor interop ------------------------------------------- */

/* fileno(): return the integer file descriptor associated with stream.
 * Returns -1 with errno = EBADF if stream has no descriptor (memory
 * streams). */
int fileno(FILE *stream);

/* fdopen(): associate an already-open file descriptor with a new stream.
 * mode is "r", "w" or "a", each optionally followed by "b" and/or "+".
 * Returns the stream, or NULL with errno set on failure.  The descriptor is
 * closed when the stream is closed. */
FILE *fdopen(int fd, const char *mode);

/* --- wide-offset seeking ------------------------------------------------ */

/* fseeko()/ftello(): fseek()/ftell() with off_t offsets. */
int fseeko(FILE *stream, off_t offset, int whence);
off_t ftello(FILE *stream);

/* --- delimited line input ---------------------------------------------- */

/* getline(): read an entire line (through the '\n', if present) into a
 * malloc'd buffer.  *lineptr must be NULL (or point to a malloc'd buffer of
 * *n bytes).  The buffer is grown with realloc as needed and always NUL
 * terminated.  Returns the number of characters stored (delimiter
 * included), or -1 when end-of-file is reached with nothing read or on
 * error (errno set). */
ssize_t getline(char **restrict lineptr, size_t *restrict n, FILE *stream);

/* getdelim(): getline() with a caller-chosen delimiter byte. */
ssize_t getdelim(char **restrict lineptr, size_t *restrict n, int delim,
                 FILE *stream);

/* --- formatted output to a descriptor ----------------------------------- */

/* dprintf()/vdprintf(): vfprintf()-style formatted output written directly
 * to a file descriptor (no stream involved).  Return the number of bytes
 * written, or -1 on error. */
int dprintf(int fd, const char *restrict format, ...);
int vdprintf(int fd, const char *restrict format, va_list ap);

/* --- memory streams ------------------------------------------------------ */

/* fmemopen(): open a stream backed by the caller's buffer.  With mode "r"
 * (optionally "+") the buffer holds size bytes to be read.  With "w"/"a"
 * writes go into the buffer: "a" starts at the first NUL (or size), "w"
 * starts empty.  When buf is NULL a buffer of size bytes is allocated and
 * released on fclose.  The stream has no file descriptor (fileno fails
 * with EBADF); fseek is not supported on memory streams. */
FILE *fmemopen(void *buf, size_t size, const char *mode);

/* open_memstream(): open a write-only stream whose accumulated output is
 * reported through *bufp / *sizep.  *bufp is set to the (malloc'd) buffer
 * at creation and never moves; *sizep is set to 0 at creation.  The caller
 * must free(*bufp) after fclose.  NOTE: this implementation does not update
 * *sizep on every write — use ftell() for the current length; the buffer
 * contents are always current and NUL terminated when the backing buffer
 * has room. */
FILE *open_memstream(char **bufp, size_t *sizep);

/* --- process pipes ------------------------------------------------------- */

/* popen(): run command via /bin/sh -c with its standard input ("w") or
 * standard output ("r") connected to a pipe; returns a stream on the parent
 * end of the pipe, or NULL on failure. */
FILE *popen(const char *command, const char *mode);

/* pclose(): close the stream, wait for the child, and return its raw
 * wait4 status (exit code = status >> 8).  Returns -1 with errno = ECHILD
 * if stream was not returned by popen(). */
int pclose(FILE *stream);

/* --- single-thread lock stubs and unlocked fast paths ------------------- */

/* This library is single-threaded in phase 2 (PH2-LIBC-REENTRANT will add
 * real recursive locks), so the POSIX stdio locking interface is a no-op
 * stub set: flockfile/funlockfile do nothing and ftrylockfile always
 * succeeds.  The *_unlocked functions are the plain fast paths. */
void flockfile(FILE *file);
int ftrylockfile(FILE *file);
void funlockfile(FILE *file);

int getc_unlocked(FILE *stream);
int getchar_unlocked(void);
int putc_unlocked(int c, FILE *stream);
int putchar_unlocked(int c);

#endif /* _C23_BITS_POSIX_STDIO_DECLARED */
#endif /* __C23_POSIX_VISIBLE */
#endif /* _C23_BITS_POSIX_STDIO_H */
