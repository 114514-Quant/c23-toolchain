/* wio.c — <wchar.h> wide-character file I/O: fgetwc / fgetws / fputwc /
 * fputws / getwc / getwchar / putwc / putwchar / ungetwc / fwide.
 * lean-c23 W2-LIBC-WCHAR.
 *
 * The multibyte encoding is UTF-8 (docs/DESIGN.md §2).  fgetwc decodes
 * byte by byte through __c23_fgetc, pushing the bytes of an aborted
 * sequence back with __c23_fungetc; fputwc encodes with utf8_put and
 * writes through __c23_fwrite_bytes.
 */
#include <errno.h>
#include <stdio.h>
#include <wchar.h>

#include "../internal/stdio_impl.h"
#include "utf8.h"

wint_t fgetwc(FILE *stream) {
    unsigned need = 0, acc = 0, cp;
    int got[4]; /* bytes of the sequence still under construction */
    int n = 0, r;

    do {
        int b = __c23_fgetc(stream);
        if (b == EOF) { /* stream ended mid-character: push it all back */
            while (n > 0)
                __c23_fungetc(got[--n], stream);
            return WEOF;
        }
        r = utf8_step((unsigned)b, &need, &acc, &cp);
        if (r == 0)
            got[n++] = b;
    } while (r == 0);

    if (r < 0) { /* invalid sequence: the offending byte is consumed, the
                  * bytes read before it are pushed back */
        while (n > 1)
            __c23_fungetc(got[--n], stream);
        errno = EILSEQ;
        return WEOF;
    }
    return (wint_t)cp;
}

wchar_t *fgetws(wchar_t *restrict s, int n, FILE *restrict stream) {
    int i = 0;

    if (n <= 0)
        return NULL;
    while (i < n - 1) {
        wint_t wc = fgetwc(stream);
        if (wc == WEOF) {
            if (i == 0)
                return NULL; /* nothing was read */
            break;
        }
        s[i++] = (wchar_t)wc;
        if (wc == (wint_t)L'\n')
            break;
    }
    s[i] = L'\0';
    return s;
}

wint_t fputwc(wchar_t c, FILE *stream) {
    char buf[4];
    int nb = utf8_put(buf, (unsigned)c);

    if (nb == 0) { /* surrogate or out of range */
        errno = EILSEQ;
        return WEOF;
    }
    if (__c23_fwrite_bytes(stream, buf, (size_t)nb) != (size_t)nb)
        return WEOF;
    return (wint_t)(unsigned)c;
}

int fputws(const wchar_t *restrict s, FILE *restrict stream) {
    size_t i;

    for (i = 0; s[i] != L'\0'; i++) {
        char buf[4];
        int nb = utf8_put(buf, (unsigned)s[i]);
        int k;

        if (nb == 0) { /* surrogate or out of range */
            errno = EILSEQ;
            return -1;
        }
        for (k = 0; k < nb; k++)
            if (__c23_fwrite_bytes(stream, buf + k, 1) != 1)
                return -1;
    }
    return 0;
}

int fwide(FILE *stream, int mode) {
    (void)stream; /* orientation is not tracked */
    if (mode > 0)
        return 1;
    if (mode < 0)
        return -1;
    return 0;
}

wint_t getwc(FILE *stream) {
    return fgetwc(stream);
}

wint_t getwchar(void) {
    return fgetwc(stdin);
}

wint_t putwc(wchar_t c, FILE *stream) {
    return fputwc(c, stream);
}

wint_t putwchar(wchar_t c) {
    return fputwc(c, stdout);
}

wint_t ungetwc(wint_t c, FILE *stream) {
    unsigned char buf[4];
    int nb, i;

    if (c == WEOF || !utf8_scalar((unsigned)c))
        return WEOF;
    nb = utf8_put((char *)buf, (unsigned)c);
    for (i = nb - 1; i >= 0; i--) /* push the bytes back in reverse */
        __c23_fungetc(buf[i], stream);
    return c;
}
