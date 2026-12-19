/* printf_s.c -- C23 Annex K formatted output (K.3.5.3.1, K.3.5.3.3-K.3.5.3.8).
 *
 * fprintf_s/printf_s and the v* forms run the shared formatting core in
 * strict mode (__c23_vformat_s): %n in the format or a null %s/%ls argument
 * is a runtime-constraint violation, the handler is called exactly once and
 * no further output is produced.  sprintf_s treats an output that does not
 * fit as a violation and sets s[0] = '\0'; snprintf_s truncates without a
 * violation and returns the would-be length.
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <stdint.h>               /* RSIZE_MAX (bits/annexk_rsize_max.h) */
#include <stdarg.h>
#include <stdio.h>

#include "annexk_impl.h"        /* __c23_vformat_s */
#include "../../internal/stdio_impl.h"

/* ---- stream output (fprintf_s / printf_s and the v* forms) ---- */

typedef struct {
  FILE *f;
  int err;
} kstreamctx;

static void kstream_out(void *c, const char *s, size_t n) {
  kstreamctx *sc = (kstreamctx *)c;
  if (!sc->err && __c23_fwrite_bytes(sc->f, s, n) != n)
    sc->err = 1;
}

static int kstream_vformat(FILE *restrict stream, const char *restrict fmt,
                           va_list ap) {
  kstreamctx sc;
  int r;
  sc.f = stream;
  sc.err = 0;
  r = __c23_vformat_s(kstream_out, &sc, fmt, ap);
  if (sc.err)
    return -1;
  return r;
}

int vfprintf_s(FILE *restrict stream, const char *restrict format,
               va_list arg) {
  if (stream == NULL || format == NULL) {
    __c23_constraint_violation("vfprintf_s: null stream or format", NULL,
                               EINVAL);
    return -1;
  }
  return kstream_vformat(stream, format, arg);
}

int fprintf_s(FILE *restrict stream, const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vfprintf_s(stream, format, ap);
  va_end(ap);
  return r;
}

int vprintf_s(const char *restrict format, va_list arg) {
  return vfprintf_s(stdout, format, arg);
}

int printf_s(const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vprintf_s(format, ap);
  va_end(ap);
  return r;
}

/* ---- sprintf_s / snprintf_s (buffer output) ---- */

typedef struct {
  char *p;      /* current write position */
  size_t room;  /* bytes we may still write (NUL not counted) */
  size_t total; /* would-be length (unbounded) */
} kbufctx;

static void kbuf_out(void *c, const char *s, size_t n) {
  kbufctx *b = (kbufctx *)c;
  b->total += n;
  if (b->room == 0)
    return;
  if (n > b->room)
    n = b->room;
  {
    size_t i;
    for (i = 0; i < n; i++)
      b->p[i] = s[i];
  }
  b->p += n;
  b->room -= n;
}

int vsprintf_s(char *restrict s, rsize_t n, const char *restrict format,
               va_list arg) {
  kbufctx b;
  int r;
  if (s == NULL || format == NULL || n == 0 || n > RSIZE_MAX) {
    if (s != NULL && n > 0 && n < RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("sprintf_s: invalid argument", NULL, EINVAL);
    return 0;
  }
  b.p = s;
  b.room = (size_t)n - 1;
  b.total = 0;
  r = __c23_vformat_s(kbuf_out, &b, format, arg);
  if (r < 0) {
    /* the core already reported the violation (%n or null %s) */
    s[0] = '\0';
    return 0;
  }
  if (b.total > (size_t)n - 1) {
    s[0] = '\0';
    __c23_constraint_violation("sprintf_s: output does not fit", NULL,
                               EINVAL);
    return 0;
  }
  *b.p = '\0';
  return (int)b.total;
}

int sprintf_s(char *restrict s, rsize_t n, const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vsprintf_s(s, n, format, ap);
  va_end(ap);
  return r;
}

int vsnprintf_s(char *restrict s, rsize_t n, const char *restrict format,
                va_list arg) {
  kbufctx b;
  int r;
  if (s == NULL || format == NULL || n == 0 || n > RSIZE_MAX) {
    if (s != NULL && n > 0 && n < RSIZE_MAX)
      s[0] = '\0';
    __c23_constraint_violation("vsnprintf_s: invalid argument", NULL, EINVAL);
    return -1;
  }
  b.p = s;
  b.room = (size_t)n - 1;
  b.total = 0;
  r = __c23_vformat_s(kbuf_out, &b, format, arg);
  if (r < 0) {
    s[0] = '\0';
    return -1;
  }
  *b.p = '\0';
  return (int)b.total; /* would-be length; truncation is not a violation */
}

int snprintf_s(char *restrict s, rsize_t n, const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vsnprintf_s(s, n, format, ap);
  va_end(ap);
  return r;
}
