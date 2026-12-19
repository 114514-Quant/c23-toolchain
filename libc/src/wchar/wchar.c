/* wchar.c — <wchar.h> wide strings, memory, conversions and the restartable
 * multibyte (UTF-8) functions. lean-c23 W2-LIBC-WCHAR.
 *
 * The only locale is "C" with UTF-8 as the multibyte encoding and wchar_t =
 * UTF-32 (docs/DESIGN.md §2), so the wide functions are the fixed-width
 * counterparts of the byte functions and "C" collation is by code unit.
 *
 * The numeric conversions (wcstol/wcstod families) copy the leading ASCII
 * run of the wide string into a narrow buffer and reuse the narrow
 * implementations: the numeric grammar is ASCII-only, so the consumed byte
 * count equals the consumed wide-character count.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

#include "utf8.h"

/* ------------------------------------------------------------------ */
/* single-byte / wide-character conversion                             */

wint_t btowc(int c) {
    if (c == EOF || (unsigned)c >= 0x80u)
        return WEOF; /* not a complete single-byte character in UTF-8 */
    return (wint_t)(unsigned char)c;
}

int wctob(wint_t c) {
    if (c == WEOF || c >= 0x80u)
        return EOF;
    return (int)c;
}

/* ------------------------------------------------------------------ */
/* restartable multibyte state                                         */

int mbsinit(const mbstate_t *ps) {
    return ps == NULL || ps->__c23_count == 0;
}

/* Decode one character starting from the state in *ps, reading at most n
 * bytes of s.  Returns the number of bytes consumed by this call, 0 for the
 * null character, (size_t)-2 for an incomplete sequence (state saved) or
 * (size_t)-1 for an invalid sequence (EILSEQ, state reset). */
static size_t mb_decode(wchar_t *pwc, const char *s, size_t n, mbstate_t *ps) {
    unsigned count = ps->__c23_count, acc = ps->__c23_value;
    unsigned cp = 0;
    size_t i = 0;

    while (i < n) {
        unsigned cp2;
        int r = utf8_step((unsigned char)s[i], &count, &acc, &cp2);
        if (r < 0) {
            ps->__c23_count = 0;
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (r == 1) {
            ps->__c23_count = 0;
            if (pwc)
                *pwc = (wchar_t)cp2;
            return cp2 == 0 ? 0 : i + 1;
        }
        i++;
    }
    ps->__c23_count = count;
    ps->__c23_value = count ? acc : 0;
    return (size_t)-2;
}

size_t mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n,
               mbstate_t *restrict ps) {
    static mbstate_t initial;

    if (s == NULL) { /* reset request */
        if (ps)
            *ps = initial;
        return 0;
    }
    if (ps == NULL) {
        static mbstate_t default_state;
        ps = &default_state;
    }
    return mb_decode(pwc, s, n, ps);
}

size_t mbrlen(const char *restrict s, size_t n, mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;

    if (ps == NULL)
        ps = &internal;
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 0;
    }
    return mb_decode(NULL, s, n, ps);
}

size_t mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len,
                 mbstate_t *restrict ps) {
    static mbstate_t initial;
    const char *s;
    size_t n = 0;

    if (src == NULL || *src == NULL)
        return (size_t)-1;
    if (ps == NULL) {
        static mbstate_t default_state;
        ps = &default_state;
    }
    for (s = *src;;) {
        wchar_t wc = 0;
        size_t r = mb_decode(&wc, s, 4, ps);
        if (r == (size_t)-1)
            return (size_t)-1;
        if (r == (size_t)-2) { /* truncated before the terminator */
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (wc == L'\0') { /* terminating null */
            if (dst != NULL) {
                if (n >= len) { /* the terminator would exceed len */
                    *src = s;
                    return n;
                }
                dst[n] = 0;
                *src = NULL;
            }
            /* dst == NULL: *src is not modified (C23 7.31.6.4.4) */
            return n;
        }
        if (dst != NULL && n >= len) { /* destination full */
            *src = s;
            return n;
        }
        if (dst != NULL)
            dst[n] = wc;
        n++;
        s += r;
    }
}

size_t wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t len,
                 mbstate_t *restrict ps) {
    size_t n = 0;
    const wchar_t *w;

    if (src == NULL || *src == NULL)
        return (size_t)-1;
    for (w = *src;; w++) {
        unsigned char buf[4];
        int nb, i;
        if (*w == 0) { /* terminating null: one zero byte */
            if (dst != NULL) {
                if (n < len) {
                    dst[n] = '\0';
                    *src = NULL;
                } else { /* the terminator would exceed len */
                    *src = w;
                }
            }
            /* dst == NULL: *src is not modified (C23 7.31.6.4.5) */
            return n;
        }
        nb = utf8_put((char *)buf, (unsigned)*w);
        if (nb == 0) {
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (dst != NULL && n + (size_t)nb > len) {
            *src = w; /* would not fit: stop before it */
            return n;
        }
        if (dst != NULL) {
            for (i = 0; i < nb; i++)
                dst[i + n] = (char)buf[i];
        }
        n += (size_t)nb;
    }
}

size_t wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict ps) {
    static mbstate_t initial;

    if (s == NULL) { /* reset request */
        if (ps)
            *ps = initial;
        return 1; /* the null character needs one byte */
    }
    if (wc == L'\0') {
        s[0] = '\0';
        if (ps)
            ps->__c23_count = 0;
        return 1;
    }
    if (!utf8_scalar((unsigned)wc)) {
        errno = EILSEQ;
        return (size_t)-1;
    }
    return (size_t)utf8_put(s, (unsigned)wc);
}
