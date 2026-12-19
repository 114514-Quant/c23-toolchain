/* printf family — sprintf/snprintf and the v* variants (buffer output).
 *
 * The formatting core is __c23_vformat (core.c); this file only provides
 * the buffer-flavoured front ends. snprintf writes at most n-1 bytes plus
 * a terminating NUL and returns the length the full output would have had
 * (C23 7.21.6.5); a size of 0 writes nothing, not even the NUL.
 */
#include <stdarg.h>
#include <stddef.h>
#include "../internal/stdio_impl.h"

typedef struct {
  char *p;        /* current write position */
  size_t room;    /* bytes we may still write (NUL not counted) */
  size_t total;   /* would-be length (unbounded) */
} bufctx;

static void buf_out(void *c, const char *s, size_t n) {
  bufctx *b = (bufctx *)c;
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

int vsnprintf(char *restrict s, size_t n, const char *restrict fmt, va_list ap) {
  bufctx b;
  int r;
  b.p = s;
  b.room = (n > 0) ? n - 1 : 0;
  b.total = 0;
  r = __c23_vformat(buf_out, &b, fmt, ap);
  if (r < 0)
    return -1;
  if (n > 0)
    *b.p = 0;
  return (int)b.total;
}

int snprintf(char *restrict s, size_t n, const char *restrict fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsnprintf(s, n, fmt, ap);
  va_end(ap);
  return r;
}

int vsprintf(char *restrict s, const char *restrict fmt, va_list ap) {
  return vsnprintf(s, (size_t)-1, fmt, ap);
}

int sprintf(char *restrict s, const char *restrict fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vsprintf(s, fmt, ap);
  va_end(ap);
  return r;
}
