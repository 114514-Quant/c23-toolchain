/* dfp_str.c — decimal string -> BID bit string, width-dispatched.
 * Plain C (no decimal types): shared by strtodN/wcstodN and the scanf
 * H/D/DD conversions. */
#include <stddef.h>
#include <string.h>
#include "../dfp_bid.h"
#include "dfp_stdio.h"

/* Longest valid subject sequence (C23 7.24.1.6) for the decimal and
 * specials forms; the hexadecimal form is handled by the callers before
 * they get here.  Mirrors the stop points of parse_num in
 * ../dfp_string.c, whose 128-bit entry point does not store the end
 * pointer itself. */
static int s_isdigd(char c)
{
    return c >= '0' && c <= '9';
}

static int s_ishexd(char c)
{
    return s_isdigd(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static int s_prefix_ci(const char *s, const char *lit)
{
    while (*lit) {
        if ((*s | 32) != *lit)
            return 0;
        s++;
        lit++;
    }
    return 1;
}

static const char *dfp_subject_end(const char *s)
{
    const char *p = s, *q, *start;
    int nint, nfrac;

    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        p++;
    start = p;                   /* nptr for the no-conversion cases */
    q = p;
    if (*q == '+' || *q == '-')
        q++;
    p = q;                       /* start of the number proper */
    if (*p == 'i' || *p == 'I') {
        if (s_prefix_ci(p, "infinity"))
            return p + 8;
        if (s_prefix_ci(p, "inf"))
            return p + 3;
        return start;
    }
    if (*p == 'n' || *p == 'N') {
        if (s_prefix_ci(p, "nan")) {
            p += 3;
            if (*p == '(') {
                const char *h = p + 1;
                while (s_ishexd(*h))
                    h++;
                if (h > p + 1 && *h == ')')
                    return h + 1;
            }
            return p;
        }
        return start;
    }
    q = p;
    while (s_isdigd(*q))
        q++;
    nint = (int)(q - p);
    if (*q == '.') {
        const char *f = q + 1;
        while (s_isdigd(*f))
            f++;
        nfrac = (int)(f - q - 1);
        if (nint + nfrac == 0)
            return p;            /* a lone "." is no conversion */
        q = q + 1 + nfrac;
    } else if (nint == 0) {
        return start;            /* no digits at all: end = nptr */
    }
    if (*q == 'e' || *q == 'E') {
        const char *e = q + 1;
        if (*e == '+' || *e == '-')
            e++;
        if (s_isdigd(*e)) {
            while (s_isdigd(*e))
                e++;
            q = e;
        }
    }
    return q;
}

void __dfp_strfrom_bits(int w, const char *s, char **end, void *out)
{
    if (w == 32) {
        __c23_bid32_t b = __c23_bid32_from_str(s, end);
        memcpy(out, &b, 4);
    } else if (w == 64) {
        __c23_bid64_t b = __c23_bid64_from_str(s, end);
        memcpy(out, &b, 8);
    } else {
        /* __c23_bid128_from_str leaves *end untouched on the success
         * path, so compute the end here instead. */
        __c23_bid128_from_str(out, s, NULL);
        if (end)
            *end = (char *)dfp_subject_end(s);
    }
}
