/* annexk_vfwprintf_s.c -- C23 Annex K wide formatted output (K.3.9.1.1,
 * K.3.9.1.3-K.3.9.1.4, K.3.9.1.6, K.3.9.1.8-K.3.9.1.9).
 *
 * fwprintf_s/wprintf_s and the v* forms run the wide format through the
 * narrow translation (wfmt.h) and the shared core in strict mode, so %n in
 * the format or a null %s/%ls argument is a runtime-constraint violation.
 * swprintf_s treats an output that does not fit as a violation and sets
 * s[0] = L'\0'; snwprintf_s truncates without a violation and returns the
 * would-be wide-character count.
 */
#include "../../internal/annexk.h" /* __c23_constraint_violation (include first) */
#include <stdint.h>               /* RSIZE_MAX (bits/annexk_rsize_max.h) */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "annexk_impl.h"        /* __c23_vformat_s */
#include "../../wchar/wfmt.h"
#include "../../internal/stdio_impl.h" /* __c23_fwrite_bytes */

/* Translate the wide format and run the strict core.  Returns whatever the
 * core returns (-1 on a reported violation), or -1 when the translated
 * format cannot be allocated. */
static int vformat_wide_s(void (*out)(void *, const char *, size_t), void *ctx,
                          const wchar_t *fmt, va_list ap) {
  char stackbuf[512];
  char *heap = NULL;
  char *nfmt;
  int r;

  nfmt = wfmt_buf(stackbuf, sizeof stackbuf, 5 * wcslen(fmt) + 16, &heap);
  if (nfmt == NULL)
    return -1;
  wfmt_translate(nfmt, fmt);
  r = __c23_vformat_s(out, ctx, nfmt, ap);
  free(heap);
  return r;
}

/* ---- stream output (fwprintf_s / wprintf_s and the v* forms) ---- */

struct kwwfile_sink {
  FILE *f;
  int err;              /* short write seen */
  unsigned long wchars; /* wide characters produced */
  unsigned acc;         /* UTF-8 decoder state */
  unsigned need;
};

static void kwfile_put(void *ctx, const char *s, size_t n) {
  struct kwwfile_sink *sk = (struct kwwfile_sink *)ctx;
  size_t i;

  for (i = 0; i < n; i++) {
    unsigned cp;
    if (utf8_step((unsigned char)s[i], &sk->need, &sk->acc, &cp) == 0)
      continue; /* sequence still incomplete */
    sk->wchars++;
  }
  if (__c23_fwrite_bytes(sk->f, s, n) != n)
    sk->err = 1;
}

int vfwprintf_s(FILE *restrict stream, const wchar_t *restrict format,
                va_list arg) {
  struct kwwfile_sink sk;
  int total;

  if (stream == NULL || format == NULL) {
    __c23_constraint_violation("vfwprintf_s: null stream or format", NULL,
                               EINVAL);
    return -1;
  }
  sk.err = 0;
  sk.wchars = 0;
  sk.acc = 0;
  sk.need = 0;
  sk.f = stream;
  total = vformat_wide_s(kwfile_put, &sk, format, arg);
  if (total < 0 || sk.err)
    return -1;
  return (int)sk.wchars;
}

int fwprintf_s(FILE *restrict stream, const wchar_t *restrict format, ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vfwprintf_s(stream, format, ap);
  va_end(ap);
  return r;
}

int vwprintf_s(const wchar_t *restrict format, va_list arg) {
  return vfwprintf_s(stdout, format, arg);
}

int wprintf_s(const wchar_t *restrict format, ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vwprintf_s(format, ap);
  va_end(ap);
  return r;
}

/* ---- bounded string output (swprintf_s / snwprintf_s and the v* forms) ----
 */

struct kwwstr_sink {
  wchar_t *buf; /* destination (never touched when n == 0) */
  size_t n;     /* destination capacity */
  size_t len;   /* wide characters produced so far */
  unsigned acc; /* UTF-8 decoder state */
  unsigned need;
};

static void kwwstr_put(void *ctx, const char *s, size_t n) {
  struct kwwstr_sink *sk = (struct kwwstr_sink *)ctx;
  size_t i;

  for (i = 0; i < n; i++) {
    unsigned cp;
    int r = utf8_step((unsigned char)s[i], &sk->need, &sk->acc, &cp);
    if (r == 0)
      continue;                 /* sequence still incomplete */
    if (r < 0)
      cp = (unsigned char)s[i]; /* lenient: keep the raw byte */
    if (sk->len + 1 < sk->n)
      sk->buf[sk->len] = (wchar_t)cp;
    sk->len++;
  }
}

int vswprintf_s(wchar_t *restrict s, rsize_t n,
                const wchar_t *restrict format, va_list arg) {
  struct kwwstr_sink sk;
  int total;

  if (s == NULL || format == NULL || n == 0 || n > RSIZE_MAX) {
    __c23_constraint_violation("vswprintf_s: null s or format, or bad n", NULL,
                               EINVAL);
    return 0; /* other runtime-constraint violations return zero */
  }
  sk.buf = s;
  sk.n = n;
  sk.len = 0;
  sk.acc = 0;
  sk.need = 0;
  total = vformat_wide_s(kwwstr_put, &sk, format, arg);
  if (total < 0) { /* violation reported by the strict core */
    if (n > 0 && n < RSIZE_MAX)
      s[0] = L'\0';
    return 0;
  }
  if (sk.len >= n) { /* result does not fit: a violation */
    __c23_constraint_violation("vswprintf_s: result does not fit", NULL,
                               EINVAL);
    s[0] = L'\0';
    return -1;
  }
  s[sk.len] = L'\0';
  return (int)sk.len;
}

int swprintf_s(wchar_t *restrict s, rsize_t n,
               const wchar_t *restrict format, ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vswprintf_s(s, n, format, ap);
  va_end(ap);
  return r;
}

int vsnwprintf_s(wchar_t *restrict s, rsize_t n,
                 const wchar_t *restrict format, va_list arg) {
  struct kwwstr_sink sk;
  int total;

  if (s == NULL || format == NULL || n == 0 || n > RSIZE_MAX) {
    __c23_constraint_violation("vsnwprintf_s: null s or format, or bad n", NULL,
                               EINVAL);
    if (s != NULL && n > 0 && n < RSIZE_MAX)
      s[0] = L'\0';
    return -1;
  }
  sk.buf = s;
  sk.n = n;
  sk.len = 0;
  sk.acc = 0;
  sk.need = 0;
  total = vformat_wide_s(kwwstr_put, &sk, format, arg);
  if (total < 0) { /* violation reported by the strict core */
    if (n > 0 && n < RSIZE_MAX)
      s[0] = L'\0';
    return -1;
  }
  if (sk.len >= n) { /* truncation is allowed */
    s[n - 1] = L'\0';
    return (int)sk.len; /* would-be wide-character count */
  }
  s[sk.len] = L'\0';
  return (int)sk.len;
}

int snwprintf_s(wchar_t *restrict s, rsize_t n,
                const wchar_t *restrict format, ...) {
  va_list ap;
  int r;

  va_start(ap, format);
  r = vsnwprintf_s(s, n, format, ap);
  va_end(ap);
  return r;
}
