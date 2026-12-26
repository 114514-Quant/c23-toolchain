/* uchar.c — <uchar.h> conversions between UTF-8 multibyte characters and
 * the char8_t / char16_t / char32_t types (C23 §7.30). lean-c23
 * W2-LIBC-WCHAR.
 *
 * The multibyte encoding is UTF-8 in the only supported locale "C"
 * (docs/DESIGN.md §2).  The restartable functions keep their progress in
 * the caller-visible mbstate_t (include/uchar.h):
 *   - while decoding (all three mbrtoc* functions): __c23_count /
 *     __c23_value as described in ../wchar/utf8.h;
 *   - mbrtoc16 with a pending low surrogate: __c23_count == 0x100,
 *     __c23_value = the surrogate value;
 *   - c16rtomb with a pending high surrogate: __c23_count == 0x100,
 *     __c23_value = the surrogate value;
 *   - mbrtoc8 with pending output units: __c23_count == 0x100 + k
 *     (k = 1..3 units still to emit), __c23_value packs them with the
 *     next unit in the lowest byte.
 * The 0x100-based markers cannot clash with the decoding states.
 */
#include <errno.h>
#include <uchar.h>

#include "../wchar/utf8.h"

/* Decode one UTF-8 character from s (at most n bytes), continuing from
 * the decoding state in *ps.  Stores the code point in *cp.  Returns the
 * number of bytes consumed by this call (0 for the null character),
 * (size_t)-2 for an incomplete sequence (state saved) or (size_t)-1 for
 * an invalid sequence (EILSEQ, state reset). */
static size_t u8_next(unsigned *cp, const char *s, size_t n, mbstate_t *ps) {
    unsigned count = ps->__c23_count, acc = ps->__c23_value;
    size_t i = 0;

    while (i < n) {
        unsigned c;
        int r = utf8_step((unsigned char)s[i], &count, &acc, &c);
        if (r < 0) {
            ps->__c23_count = 0;
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (r == 1) {
            ps->__c23_count = 0;
            *cp = c;
            return c == 0 ? 0 : i + 1;
        }
        i++;
    }
    ps->__c23_count = count;
    ps->__c23_value = count ? acc : 0;
    return (size_t)-2;
}

/* ------------------------------------------------------------------ */
/* char32_t                                                            */

size_t mbrtoc32(char32_t *restrict pc32, const char *restrict s, size_t n,
                mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;
    unsigned cp;
    size_t r;

    if (ps == NULL)
        ps = &internal;
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 0;
    }
    r = u8_next(&cp, s, n, ps);
    if (r == (size_t)-1 || r == (size_t)-2)
        return r;
    if (pc32)
        *pc32 = (char32_t)cp;
    return r;
}

size_t c32rtomb(char *restrict s, char32_t c32, mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;
    unsigned c = (unsigned)c32;

    if (ps == NULL)
        ps = &internal;
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 1;
    }
    if (c == 0) { /* null character: one byte, state reset */
        ps->__c23_count = 0;
        s[0] = '\0';
        return 1;
    }
    if (!utf8_scalar(c)) {
        errno = EILSEQ;
        return (size_t)-1;
    }
    return (size_t)utf8_put(s, c);
}

/* ------------------------------------------------------------------ */
/* char16_t                                                            */

size_t mbrtoc16(char16_t *restrict pc16, const char *restrict s, size_t n,
                mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;
    unsigned cp;
    size_t r;

    if (ps == NULL)
        ps = &internal;
    if (ps->__c23_count == 0x100) { /* pending low surrogate */
        if (pc16)
            *pc16 = (char16_t)ps->__c23_value;
        ps->__c23_count = 0;
        return (size_t)-3;
    }
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 0;
    }
    r = u8_next(&cp, s, n, ps);
    if (r == (size_t)-1 || r == (size_t)-2)
        return r;
    if (cp >= 0x10000) { /* astral plane: emit the high surrogate now and
                          * save the low one for the next call */
        ps->__c23_count = 0x100;
        ps->__c23_value = 0xDC00 | (cp & 0x3FF);
        if (pc16)
            *pc16 = (char16_t)(0xD800 | ((cp - 0x10000) >> 10));
    } else if (pc16) {
        *pc16 = (char16_t)cp;
    }
    return r;
}

size_t c16rtomb(char *restrict s, char16_t c16, mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;
    unsigned c = (unsigned)c16;

    if (ps == NULL)
        ps = &internal;
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 1;
    }
    if (ps->__c23_count == 0x100) { /* high surrogate pending */
        unsigned hi = ps->__c23_value;
        unsigned cp;
        int nb;

        ps->__c23_count = 0;
        if (c < 0xDC00 || c > 0xDFFF) { /* not the matching low surrogate */
            errno = EILSEQ;
            return (size_t)-1;
        }
        cp = 0x10000 + ((hi - 0xD800) << 10) + (c - 0xDC00);
        nb = utf8_put(s, cp);
        if (nb == 0) { /* unreachable: cp is a scalar by construction */
            errno = EILSEQ;
            return (size_t)-1;
        }
        return (size_t)nb;
    }
    if (c >= 0xD800 && c <= 0xDBFF) { /* high surrogate: wait for the low */
        ps->__c23_count = 0x100;
        ps->__c23_value = c;
        return 0;
    }
    if (c >= 0xDC00 && c <= 0xDFFF) { /* lone low surrogate */
        errno = EILSEQ;
        return (size_t)-1;
    }
    if (c == 0) { /* null character: one byte, state reset */
        ps->__c23_count = 0;
        s[0] = '\0';
        return 1;
    }
    return (size_t)utf8_put(s, c); /* 2..3 bytes for a BMP scalar */
}

/* ------------------------------------------------------------------ */
/* char8_t                                                             */

size_t mbrtoc8(char8_t *restrict pc8, const char *restrict s, size_t n,
               mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;
    unsigned cp;
    size_t r;

    if (ps == NULL)
        ps = &internal;
    if (ps->__c23_count > 0x100) { /* pending output units */
        if (pc8)
            *pc8 = (char8_t)(ps->__c23_value & 0xFF);
        ps->__c23_value >>= 8;
        if (--ps->__c23_count == 0x100)
            ps->__c23_count = 0; /* last pending unit emitted */
        return (size_t)-3;
    }
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 0;
    }
    r = u8_next(&cp, s, n, ps);
    if (r == (size_t)-1 || r == (size_t)-2)
        return r;
    { /* emit the first UTF-8 unit, pack the rest into the state */
        char buf[4];
        int nb = utf8_put(buf, cp);
        int k;

        if (pc8)
            *pc8 = (char8_t)(unsigned char)buf[0];
        if (nb > 1) {
            ps->__c23_value = 0;
            for (k = nb - 1; k >= 1; k--) /* next unit in the lowest byte */
                ps->__c23_value =
                    (ps->__c23_value << 8) | (unsigned char)buf[k];
            ps->__c23_count = 0x100u + (unsigned)(nb - 1);
        }
    }
    return r;
}

size_t c8rtomb(char *restrict s, char8_t c8, mbstate_t *restrict ps) {
    static mbstate_t initial;
    static mbstate_t internal;
    unsigned count, acc, cp;
    int r;

    if (ps == NULL)
        ps = &internal;
    if (s == NULL) { /* reset request */
        *ps = initial;
        return 1;
    }
    count = ps->__c23_count;
    acc = ps->__c23_value;
    r = utf8_step((unsigned)c8, &count, &acc, &cp);
    if (r == 1) { /* complete character: regenerate the whole sequence */
        ps->__c23_count = 0;
        return (size_t)utf8_put(s, cp);
    }
    if (r == 0) { /* more units needed: remember the state */
        ps->__c23_count = count;
        ps->__c23_value = acc;
        return 0;
    }
    /* invalid unit (lone continuation, bad lead, bad range): EILSEQ */
    ps->__c23_count = 0;
    errno = EILSEQ;
    return (size_t)-1;
}
