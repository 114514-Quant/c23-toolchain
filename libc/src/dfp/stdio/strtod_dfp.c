/* strtod_dfp.c — strtod32/64/128 and wcstod32/64/128 (C23 7.24.1.6).
 *
 * The narrow core (below the public wrappers) is plain C and is shared
 * with the scanf H/D/DD conversions; only the public entry points need
 * decimal types, so they alone sit inside the portability guard. */
#include <errno.h>
#include <fenv.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#include "../dfp_bid.h"
#include "dfp_stdio.h"

/* Parse the subject sequence at s (already positioned after leading
 * whitespace) into a BID bit string of width w (32/64/128).  Stores
 * w/8 bytes at *out and the end pointer through *endp (nptr when no
 * conversion was performed). */
static void strto_bits(int w, const char *nptr, char **endptr, void *out)
{
    const char *p = nptr;
    char *end;
    int neg = 0, sticky = 0;
    unsigned long long m;
    long e2;
    size_t used;

    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        p++;
    used = __dfp_scan_hex(p, &neg, &m, &e2, &sticky);
    if (used) {
        char buf[16400];
        int rc = __dfp_render_hex(neg, m, e2, buf);
        if (rc == -1)
            memcpy(buf, "1e999999", 9);
        else if (rc == -2)
            memcpy(buf, "1e-999999", 10);
        __dfp_strfrom_bits(w, buf, NULL, out);
        if (endptr)
            *endptr = (char *)(p + used);
    } else {
        __dfp_strfrom_bits(w, p, &end, out);
        if (endptr)
            *endptr = (char *)((end == p) ? nptr : end);
    }
}

static void wcsto_bits(int w, const wchar_t *nptr, wchar_t **endptr, void *out)
{
    size_t len = 0, i;
    char buf[256];
    char *bp = buf, *heap = NULL, *end;
    const wchar_t *q;

    while (nptr[len])
        len++;
    if (len + 1 > sizeof buf) {
        heap = (char *)malloc(len + 1);
        if (heap)
            bp = heap;
        else
            len = sizeof buf - 1;
    }
    for (i = 0; i < len; i++)
        bp[i] = (nptr[i] > 0 && nptr[i] < 128) ? (char)nptr[i] : (char)0xff;
    bp[len] = 0;
    strto_bits(w, bp, &end, out);
    if (endptr) {
        if (end == bp)
            *endptr = (wchar_t *)nptr;
        else
            *endptr = (wchar_t *)nptr + ((end - bp) > (ptrdiff_t)len
                                            ? (ptrdiff_t)len
                                            : (end - bp));
    }
    free(heap);
}

/* The public entry points need decimal types; the libc also builds
 * with host compilers that have none. */
#ifdef __DEC32_MANT_DIG__

_Decimal32 strtod32(const char *restrict nptr, char **restrict endptr)
{
    _Decimal32 r;
    strto_bits(32, nptr, endptr, &r);
    return r;
}

_Decimal64 strtod64(const char *restrict nptr, char **restrict endptr)
{
    _Decimal64 r;
    strto_bits(64, nptr, endptr, &r);
    return r;
}

_Decimal128 strtod128(const char *restrict nptr, char **restrict endptr)
{
    _Decimal128 r;
    strto_bits(128, nptr, endptr, &r);
    return r;
}

_Decimal32 wcstod32(const wchar_t *restrict nptr, wchar_t **restrict endptr)
{
    _Decimal32 r;
    wcsto_bits(32, nptr, endptr, &r);
    return r;
}

_Decimal64 wcstod64(const wchar_t *restrict nptr, wchar_t **restrict endptr)
{
    _Decimal64 r;
    wcsto_bits(64, nptr, endptr, &r);
    return r;
}

_Decimal128 wcstod128(const wchar_t *restrict nptr, wchar_t **restrict endptr)
{
    _Decimal128 r;
    wcsto_bits(128, nptr, endptr, &r);
    return r;
}
#endif /* __DEC32_MANT_DIG__ */
