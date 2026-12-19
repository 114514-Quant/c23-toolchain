/* files_s.c -- C23 Annex K file-access functions (K.3.5.1).
 *
 * tmpfile_s/tmpnam_s wrap the plain tmpfile()/tmpnam() (which already use
 * exclusive creation and 0600 permissions).  fopen_s opens through the raw
 * SYS_open syscall and fdopen() so that it can honour the Annex K rule that
 * files created for writing without the 'u' mode flag get permissions that
 * exclude other users (0600 here; 'u' gives the usual 0666).
 */
#define _POSIX_C_SOURCE 200809L /* fdopen(); clang -std=c2x (host libc build) hides it otherwise (FIX-P2-MAN54) */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <stdint.h>               /* RSIZE_MAX (bits/annexk_rsize_max.h) */
#include <stdio.h>
#include <string.h>

#include "../../internal/stdio_impl.h"
#include "../../internal/syscall.h"

#define _K_O_RDONLY 0
#define _K_O_WRONLY 1
#define _K_O_RDWR 2
#define _K_O_CREAT 0100
#define _K_O_EXCL 0200
#define _K_O_TRUNC 01000
#define _K_O_APPEND 02000

/* Parse an fopen_s mode string: r/w/a, then any number of + b x u.
 * Returns the open(2) flags, or -1 if the mode is invalid.
 * *up sets when the 'u' (unprivileged creation) flag is present. */
static int parse_mode_s(const char *mode, int *up) {
  int base = -1, plus = 0, excl = 0;
  const char *m;

  *up = 0;
  if (mode == NULL)
    return -1;
  switch (mode[0]) {
  case 'r':
    base = _K_O_RDONLY;
    break;
  case 'w':
    base = _K_O_WRONLY | _K_O_CREAT | _K_O_TRUNC;
    break;
  case 'a':
    base = _K_O_WRONLY | _K_O_CREAT | _K_O_APPEND;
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
    else if (*m == 'u')
      *up = 1;
    else
      return -1;
  }
  if (plus)
    base = (base & ~_K_O_WRONLY) | _K_O_RDWR;
  if (excl)
    base |= _K_O_EXCL;
  return base;
}

errno_t fopen_s(FILE *restrict *restrict streamptr,
                const char *restrict filename, const char *restrict mode) {
  int oflags, up, wr;
  long fd;
  errno_t e;
  FILE *f;
  char fmode[8]; /* mode for fdopen: 'x' and 'u' are fopen_s-only */

  if (streamptr == NULL) {
    __c23_constraint_violation("fopen_s: null streamptr", NULL, EINVAL);
    return EINVAL;
  }
  *streamptr = NULL;
  if (filename == NULL || mode == NULL) {
    __c23_constraint_violation("fopen_s: null filename or mode", NULL, EINVAL);
    return EINVAL;
  }
  oflags = parse_mode_s(mode, &up);
  if (oflags < 0) {
    __c23_constraint_violation("fopen_s: invalid mode", NULL, EINVAL);
    return EINVAL;
  }
  wr = (oflags & _K_O_WRONLY) != 0 || (oflags & _K_O_RDWR) != 0;
  /* Files created for writing without 'u' exclude other users (K.3.5.2.1). */
  fd = __syscall_ret(__syscall3(SYS_open, (long)filename, oflags,
                                (wr && (oflags & _K_O_CREAT) && !up) ? 0600
                                                                     : 0666));
  if (fd < 0) {
    e = errno ? errno : EIO;
    return e;
  }
  {
    const char *m;
    size_t i = 0;
    for (m = mode; *m != '\0' && i + 1 < sizeof fmode; m++) {
      if (*m == 'x' || *m == 'u')
        continue; /* not meaningful to fdopen */
      fmode[i++] = *m;
    }
    fmode[i] = '\0';
  }
  f = fdopen((int)fd, fmode);
  if (f == NULL) {
    __syscall1(SYS_close, fd);
    return ENOMEM;
  }
  *streamptr = f;
  return 0;
}

errno_t freopen_s(FILE *restrict *restrict newstreamptr,
                  const char *restrict filename, const char *restrict mode,
                  FILE *restrict stream) {
  unsigned char *saved_buf;
  size_t saved_bufsize;
  FILE *r;

  if (newstreamptr == NULL) {
    __c23_constraint_violation("freopen_s: null newstreamptr", NULL, EINVAL);
    return EINVAL;
  }
  if (mode == NULL || (filename != NULL && stream == NULL)) {
    __c23_constraint_violation("freopen_s: null mode or stream", NULL, EINVAL);
    *newstreamptr = NULL;
    return EINVAL;
  }
  if (filename == NULL) {
    /* Reopening the same file (mode change) is not supported; keep the
     * stream associated and report success, as nothing was closed. */
    *newstreamptr = stream;
    return 0;
  }
  /* freopen() clears the buffer pointer; streams whose buffer was
   * pre-assigned (fdopen()'s private pool) must keep it, because the
   * refill path only knows how to reassign buffers of its own pool. */
  saved_buf = stream->buf;
  saved_bufsize = stream->bufsize;
  r = freopen(filename, mode, stream);
  if (r == NULL) {
    *newstreamptr = NULL;
    return errno ? errno : EINVAL;
  }
  if (r->buf == NULL && saved_buf != NULL) {
    r->buf = saved_buf;
    r->bufsize = saved_bufsize;
  }
  *newstreamptr = r;
  return 0;
}

errno_t tmpfile_s(FILE *restrict *restrict s) {
  if (s == NULL) {
    __c23_constraint_violation("tmpfile_s: null argument", NULL, EINVAL);
    return EINVAL;
  }
  *s = tmpfile();
  if (*s == NULL)
    return errno ? errno : EIO;
  return 0;
}

errno_t tmpnam_s(char *restrict s, rsize_t maxsize) {
  char buf[L_tmpnam];
  char *r;
  size_t n;

  if (s == NULL || maxsize == 0 || maxsize > RSIZE_MAX) {
    if (s != NULL && maxsize > 0 && maxsize < RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("tmpnam_s: invalid argument", NULL, EINVAL);
    return EINVAL;
  }
  if (tmpnam(buf) == NULL) {
    s[0] = '\0';
    return -1; /* no unique name could be generated */
  }
  n = strlen(buf);
  if (n + 1 > maxsize) {
    s[0] = '\0';
    __c23_constraint_violation("tmpnam_s: name does not fit", NULL, EINVAL);
    return EINVAL;
  }
  memcpy(s, buf, n + 1);
  return 0;
}
