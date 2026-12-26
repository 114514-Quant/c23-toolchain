/* LOCKED (Leader-owned): internal contract shared by the stdio, printf and scanf implementation
 * tasks. include/stdio.h declares `typedef struct _c23_FILE FILE;` (opaque); this is the full type. */
#ifndef _C23_STDIO_IMPL_H
#define _C23_STDIO_IMPL_H
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

#define _C23_F_READ   1   /* opened for reading */
#define _C23_F_WRITE  2   /* opened for writing */
#define _C23_F_APPEND 4
#define _C23_F_EOF    8
#define _C23_F_ERR    16
#define _C23_F_OWNBUF 32  /* buffer allocated by the library */

struct _c23_FILE {
  int fd;                 /* kernel file descriptor */
  int flags;              /* _C23_F_* */
  int bufmode;            /* _IOFBF, _IOLBF or _IONBF */
  unsigned char *buf;     /* buffer (NULL for unbuffered) */
  size_t bufsize;
  size_t rpos, rend;      /* read buffer: next byte, end of valid data */
  size_t wpos;            /* write buffer: bytes pending */
  int last_op;            /* 0 none, 1 read, 2 write (for switching between input and output) */
  unsigned char ungot[8]; /* ungetc pushback (LIFO) */
  int nungot;
  long long offset;       /* file position of buf[0] when reading (for ftell) */
  struct _c23_FILE *next; /* list of open streams, flushed at exit */
  /* Recursive stream lock (flockfile/funlockfile; PH2-LIBC-REENTRANT-STDIO).
   * Mechanism mirrors the recursive mutex of libc/src/thread/sync/mutex.c —
   * CAS on a state word, futex sleep, approximate waiter count — built on the
   * shared primitives of internal/atomic.h and internal/thread.h (called, not
   * modified).  It lives in the FILE itself and is all-zero when unlocked, so
   * every creation path (the dynamic allocator __c23_file_alloc() in
   * stdio.c) starts with a valid unlocked lock without runtime
   * initialisation. */
  int lock_state;   /* 0 = unlocked, 1 = locked (the futex word) */
  int lock_waiters; /* threads sleeping in __futex_wait on lock_state */
  int lock_owner;   /* kernel tid of the owner while locked */
  int lock_count;   /* recursion depth of the owner */
};

/* Implemented by the stdio task (libc/src/stdio/): */
size_t __c23_fwrite_bytes(FILE *f, const void *p, size_t n);   /* buffered write; returns bytes written */
int __c23_fgetc(FILE *f);                                        /* EOF on end/error */
int __c23_fungetc(int c, FILE *f);
int __c23_flush_all(void);                                       /* called by exit() */
FILE *__c23_file_alloc(int fd, int readable, int writable, int append); /* dynamic FILE+buffer allocation, shared by every creation path */

/* Recursive stream lock (PH2-LIBC-REENTRANT-STDIO), implemented by the stdio
 * task on the lock_* fields above.  The public flockfile/funlockfile/
 * ftrylockfile are thin wrappers; the hooks let the printf/scanf tasks and
 * exit() take the same lock at operation granularity. */
void __c23_file_lock(FILE *f);
int __c23_file_trylock(FILE *f);
void __c23_file_unlock(FILE *f);

/* Implemented by the printf task (libc/src/printf/): formatting core shared by all printf variants.
 * `out(ctx, s, n)` receives output chunks; returns the number of characters produced or -1. */
int __c23_vformat(void (*out)(void *ctx, const char *s, size_t n), void *ctx, const char *fmt, va_list ap);

/* Implemented by the scanf task (libc/src/scanf/): scanning core shared by all scanf variants.
 * `get(ctx)` returns the next byte or EOF; `unget(c, ctx)` pushes one byte back. */
int __c23_vscan(int (*get)(void *ctx), void (*unget)(int c, void *ctx), void *ctx, const char *fmt, va_list ap);

#endif
