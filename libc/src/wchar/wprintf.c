/* wprintf.c — <wchar.h> wide formatted output: swprintf / vswprintf /
 * fwprintf / vfwprintf / wprintf / vwprintf. lean-c23 W2-LIBC-WCHAR.
 *
 * The wide format is translated to the narrow form (wfmt.h) and handed to
 * the shared __c23_vformat core; its UTF-8 output is either decoded back
 * into the wide destination buffer (swprintf) or written to the byte
 * stream unchanged while counting the wide characters (fwprintf).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "../internal/stdio_impl.h"
#include "wfmt.h"

/* Translate fmt and run the narrow core.  Returns whatever the core
 * returns, or -1 when the translated format cannot be allocated. */
static int vformat_wide(void (*out)(void *, const char *, size_t), void *ctx,
                        const wchar_t *fmt, va_list ap) {
    char stackbuf[512];
    char *heap = NULL;
    char *nfmt = wfmt_buf(stackbuf, sizeof stackbuf,
                          5 * wcslen(fmt) + 16, &heap);
    int r;

    if (nfmt == NULL)
        return -1;
    wfmt_translate(nfmt, fmt);
    r = __c23_vformat(out, ctx, nfmt, ap);
    free(heap);
    return r;
}

/* ---- swprintf: decode the core's UTF-8 output into a wide buffer ---- */

struct wstr_sink {
    wchar_t *buf; /* destination (never touched when n == 0) */
    size_t n;     /* destination capacity */
    size_t len;   /* wide characters produced so far */
    unsigned acc; /* UTF-8 decoder state */
    unsigned need;
};

static void wsnk_put(void *ctx, const char *s, size_t n) {
    struct wstr_sink *sk = ctx;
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

int vswprintf(wchar_t *restrict ws, size_t n, const wchar_t *restrict format,
              va_list arg) {
    struct wstr_sink sk;
    int total;

    sk.buf = ws;
    sk.n = n;
    sk.len = 0;
    sk.acc = 0;
    sk.need = 0;
    total = vformat_wide(wsnk_put, &sk, format, arg);
    if (total < 0)
        return -1; /* the core failed (e.g. out of memory) */
    if (sk.len >= n) { /* n or more wide characters: truncated */
        if (n > 0)
            ws[n - 1] = L'\0';
        return -1;
    }
    ws[sk.len] = L'\0';
    return (int)sk.len;
}

int swprintf(wchar_t *restrict ws, size_t n, const wchar_t *restrict format,
             ...) {
    va_list ap;
    int r;

    va_start(ap, format);
    r = vswprintf(ws, n, format, ap);
    va_end(ap);
    return r;
}

/* ---- fwprintf: write the core's UTF-8 output to the byte stream ---- */

struct wfile_sink {
    FILE *f;
    int err;              /* short write seen */
    unsigned long wchars; /* wide characters produced */
    unsigned acc;         /* UTF-8 decoder state */
    unsigned need;
};

static void wfile_put(void *ctx, const char *s, size_t n) {
    struct wfile_sink *sk = ctx;
    size_t i;

    for (i = 0; i < n; i++) {
        unsigned cp;
        if (utf8_step((unsigned char)s[i], &sk->need, &sk->acc, &cp) == 0)
            continue; /* sequence still incomplete */
        sk->wchars++; /* complete character (or lenient raw byte) */
    }
    if (__c23_fwrite_bytes(sk->f, s, n) != n)
        sk->err = 1;
}

int vfwprintf(FILE *restrict stream, const wchar_t *restrict format,
              va_list arg) {
    struct wfile_sink sk;
    int total;

    sk.f = stream;
    sk.err = 0;
    sk.wchars = 0;
    sk.acc = 0;
    sk.need = 0;
    total = vformat_wide(wfile_put, &sk, format, arg);
    if (total < 0 || sk.err)
        return -1;
    return (int)sk.wchars;
}

int fwprintf(FILE *restrict stream, const wchar_t *restrict format, ...) {
    va_list ap;
    int r;

    va_start(ap, format);
    r = vfwprintf(stream, format, ap);
    va_end(ap);
    return r;
}

int vwprintf(const wchar_t *restrict format, va_list arg) {
    return vfwprintf(stdout, format, arg);
}

int wprintf(const wchar_t *restrict format, ...) {
    va_list ap;
    int r;

    va_start(ap, format);
    r = vwprintf(format, ap);
    va_end(ap);
    return r;
}
