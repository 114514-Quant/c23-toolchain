/* wscanf.c — <wchar.h> wide formatted input: swscanf / vswscanf /
 * fwscanf / vfwscanf / wscanf / vwscanf. lean-c23 W2-LIBC-WCHAR.
 *
 * The wide format is translated to the narrow form (wfmt.h) and the wide
 * input is converted to UTF-8, so the shared __c23_vscan core can consume
 * it through get/unget callbacks.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "../internal/stdio_impl.h"
#include "wfmt.h"

/* Feed the core from a UTF-8 byte buffer. */
struct wbytes {
    const unsigned char *cur;
    const unsigned char *begin;
    const unsigned char *end;
};

static int wbytes_get(void *ctx) {
    struct wbytes *b = ctx;

    if (b->cur >= b->end)
        return EOF;
    return *b->cur++;
}

static void wbytes_unget(int c, void *ctx) {
    struct wbytes *b = ctx;

    (void)c; /* the buffer is never modified: just step back */
    if (b->cur > b->begin)
        b->cur--;
}

/* Feed the core from a FILE through the stdio contract. */
struct wfile_src {
    FILE *f;
};

static int wfile_get(void *ctx) {
    return __c23_fgetc(((struct wfile_src *)ctx)->f);
}

static void wfile_unget(int c, void *ctx) {
    __c23_fungetc(c, ((struct wfile_src *)ctx)->f);
}

/* Translate fmt and run the narrow scan core.  Returns whatever the core
 * returns, or -1 when the translated format cannot be allocated. */
static int vscan_wide(int (*get)(void *), void (*unget)(int, void *),
                      void *ctx, const wchar_t *fmt, va_list ap) {
    char stackbuf[512];
    char *heap = NULL;
    char *nfmt = wfmt_buf(stackbuf, sizeof stackbuf,
                          5 * wcslen(fmt) + 16, &heap);
    int r;

    if (nfmt == NULL)
        return -1;
    wfmt_translate(nfmt, fmt);
    r = __c23_vscan(get, unget, ctx, nfmt, ap);
    free(heap);
    return r;
}

int vswscanf(const wchar_t *restrict ws, const wchar_t *restrict format,
             va_list arg) {
    size_t wn = wcslen(ws);
    unsigned char stackbuf[512];
    unsigned char *heap = NULL, *bytes;
    struct wbytes b;
    size_t i, o = 0;
    int r;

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
    r = vscan_wide(wbytes_get, wbytes_unget, &b, format, arg);
    free(heap);
    return r;
}

int swscanf(const wchar_t *restrict ws, const wchar_t *restrict format, ...) {
    va_list ap;
    int r;

    va_start(ap, format);
    r = vswscanf(ws, format, ap);
    va_end(ap);
    return r;
}

int vfwscanf(FILE *restrict stream, const wchar_t *restrict format,
             va_list arg) {
    struct wfile_src src;

    src.f = stream;
    return vscan_wide(wfile_get, wfile_unget, &src, format, arg);
}

int fwscanf(FILE *restrict stream, const wchar_t *restrict format, ...) {
    va_list ap;
    int r;

    va_start(ap, format);
    r = vfwscanf(stream, format, ap);
    va_end(ap);
    return r;
}

int vwscanf(const wchar_t *restrict format, va_list arg) {
    return vfwscanf(stdin, format, arg);
}

int wscanf(const wchar_t *restrict format, ...) {
    va_list ap;
    int r;

    va_start(ap, format);
    r = vwscanf(format, ap);
    va_end(ap);
    return r;
}
