/* annexk_vfwscanf_s.c -- C23 Annex K wide formatted input (K.3.9.1.2,
 * K.3.9.1.5, K.3.9.1.7, K.3.9.1.10-K.3.9.1.13).
 *
 * The entry points translate the wide format to the narrow form (wfmt.h),
 * feed the shared scanning core in strict mode (__c23_vscan_s) from UTF-8
 * bytes (string source) or the byte stream (file source), and apply the
 * same runtime constraints as the narrow fscanf_s family: any null
 * receiving pointer is a violation, and the c, s and [ conversions take a
 * pair of arguments (pointer, rsize_t size) unless assignment-suppressed.
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "annexk_impl.h"        /* __c23_vscan_s */
#include "../../internal/stdio_impl.h"
#include "../../wchar/wfmt.h"

/* Feed the core from a UTF-8 byte buffer (wide string source). */
struct kwbytes {
  const unsigned char *cur;
  const unsigned char *begin;
  const unsigned char *end;
};

static int kwbytes_get(void *ctx) {
  struct kwbytes *b = (struct kwbytes *)ctx;
  if (b->cur >= b->end)
    return -1;
  return *b->cur++;
}

static void kwbytes_unget(int c, void *ctx) {
  struct kwbytes *b = (struct kwbytes *)ctx;
  (void)c; /* the buffer is never modified: just step back */
  if (b->cur > b->begin)
    b->cur--;
}

/* Feed the core from a FILE through the stdio contract. */
struct kwfile_src {
  FILE *f;
};

static int kwfile_get(void *ctx) {
  return __c23_fgetc(((struct kwfile_src *)ctx)->f);
}

static void kwfile_unget(int c, void *ctx) {
  __c23_fungetc(c, ((struct kwfile_src *)ctx)->f);
}

/* Translate fmt and run the strict scan core.  Returns whatever the core
 * returns, or -1 when the translated format cannot be allocated. */
static int vscan_wide_s(int (*get)(void *), void (*unget)(int, void *),
                        void *ctx, const wchar_t *fmt, va_list ap) {
  char stackbuf[512];
  char *heap = NULL;
  char *nfmt;
  int r;

  nfmt = wfmt_buf(stackbuf, sizeof stackbuf, 5 * wcslen(fmt) + 16, &heap);
  if (nfmt == NULL)
    return -1;
  wfmt_translate(nfmt, fmt);
  r = __c23_vscan_s(get, unget, ctx, nfmt, ap);
  free(heap);
  return r;
}

int vfwscanf_s(FILE *restrict stream, const wchar_t *restrict format,
               va_list arg) {
  struct kwfile_src src;

  if (stream == NULL || format == NULL) {
    __c23_constraint_violation("vfwscanf_s: null stream or format", NULL,
                               EINVAL);
    return EOF;
  }
  src.f = stream;
  return vscan_wide_s(kwfile_get, kwfile_unget, &src, format, arg);
}

int fwscanf_s(FILE *restrict stream, const wchar_t *restrict format, ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vfwscanf_s(stream, format, ap);
  va_end(ap);
  return r;
}

int vwscanf_s(const wchar_t *restrict format, va_list arg) {
  return vfwscanf_s(stdin, format, arg);
}

int wscanf_s(const wchar_t *restrict format, ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vfwscanf_s(stdin, format, ap);
  va_end(ap);
  return r;
}

int vswscanf_s(const wchar_t *restrict ws, const wchar_t *restrict format,
               va_list arg) {
  size_t wn = wcslen(ws);
  unsigned char stackbuf[512];
  unsigned char *heap = NULL, *bytes;
  struct kwbytes b;
  size_t i, o = 0;
  int r;

  if (ws == NULL || format == NULL) {
    __c23_constraint_violation("vswscanf_s: null string or format", NULL,
                               EINVAL);
    return EOF;
  }

  /* Encode the wide string as UTF-8; the core stops at end of input, like
   * the narrow string source at the NUL terminator. */
  if (4 * wn + 1 <= sizeof stackbuf) {
    bytes = stackbuf;
  } else {
    heap = (unsigned char *)malloc(4 * wn + 1);
    if (heap == NULL)
      return -1;
    bytes = heap;
  }
  for (i = 0; i < wn; i++) {
    unsigned c = (unsigned)ws[i];
    char tmp[4];
    int nb = utf8_put(tmp, c);
    int k;

    if (nb == 0)
      bytes[o++] = (unsigned char)c; /* lenient: invalid scalar */
    else
      for (k = 0; k < nb; k++)
        bytes[o++] = (unsigned char)tmp[k];
  }
  b.cur = b.begin = bytes;
  b.end = bytes + o;
  r = vscan_wide_s(kwbytes_get, kwbytes_unget, &b, format, arg);
  free(heap);
  return r;
}

int swscanf_s(const wchar_t *restrict ws, const wchar_t *restrict format,
              ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vswscanf_s(ws, format, ap);
  va_end(ap);
  return r;
}
