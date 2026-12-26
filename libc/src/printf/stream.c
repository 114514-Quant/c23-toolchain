/* printf family — printf/fprintf and the v* variants (stream output).
 *
 * The formatting core is __c23_vformat (core.c); output goes through
 * __c23_fwrite_bytes (libc/src/stdio/), the buffered-write entry point of
 * the stdio module, so all buffering and flushing is owned by stdio.
 * On a write error the functions return -1 (the stream's error flag is
 * set by the stdio layer).
 */
#include <stdarg.h>
#include "../internal/stdio_impl.h"

typedef struct {
  FILE *f;
  int err;
} streamctx;

static void stream_out(void *c, const char *s, size_t n) {
  streamctx *sc = (streamctx *)c;
  if (sc->err)
    return;
  if (__c23_fwrite_bytes(sc->f, s, n) != n)
    sc->err = 1;
}

int vfprintf(FILE *restrict stream, const char *restrict format, va_list ap) {
  streamctx sc;
  int r;
  sc.f = stream;
  sc.err = 0;
  r = __c23_vformat(stream_out, &sc, format, ap);
  if (sc.err)
    return -1;
  return r;
}

int fprintf(FILE *restrict stream, const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vfprintf(stream, format, ap);
  va_end(ap);
  return r;
}

int vprintf(const char *restrict format, va_list ap) {
  return vfprintf(stdout, format, ap);
}

int printf(const char *restrict format, ...) {
  va_list ap;
  int r;
  va_start(ap, format);
  r = vfprintf(stdout, format, ap);
  va_end(ap);
  return r;
}
