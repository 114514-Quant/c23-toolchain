/* dfp_hex.c — hexadecimal floating subject sequences for the decimal
 * types (strtodN, wcstodN, scanf H/D/DD).
 *
 * Two jobs:
 *  1. __dfp_scan_hex  — recognize and scan "0x h.h p+-d" (C23 7.24.1.6).
 *  2. __dfp_render_hex — render the exact decimal expansion of the
 *     scanned binary value so it can be rounded by the decimal string
 *     machinery (__c23_bidN_from_str) with the current rounding mode.
 */
#include <stddef.h>
#include "../dfp_bid.h"
#include "dfp_stdio.h"

static int xval(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* the 64-bit mantissa window holds 16 hex digits */
#define HEXW 16

size_t __dfp_scan_hex(const char *s, int *negp, unsigned long long *mp,
                      long *e2p, int *stickyp)
{
    unsigned long long m = 0;
    long e2 = 0;
    int i = 0, nd = 0, any = 0, sticky = 0, neg = 0;

    if (s[i] == '+') {
        i++;
    } else if (s[i] == '-') {
        neg = 1;
        i++;
    }
    if (!(s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')))
        return 0;
    i += 2;
    for (;; i++) {              /* integer part */
        int d = xval(s[i]);
        if (d < 0)
            break;
        any = 1;
        if (m == 0 && d == 0)
            continue;           /* leading zeros do not shift */
        if (nd < HEXW) {
            m = (m << 4) | (unsigned)d;
            nd++;
        } else {
            e2 += 4;
            sticky |= (d != 0);
        }
    }
    if (s[i] == '.') {
        i++;
        for (;; i++) {          /* fraction part: every digit shifts */
            int d = xval(s[i]);
            if (d < 0)
                break;
            any = 1;
            e2 -= 4;
            if (m == 0 && d == 0)
                continue;
            if (nd < HEXW) {
                m = (m << 4) | (unsigned)d;
                nd++;
            } else {
                sticky |= (d != 0);
            }
        }
    }
    if (!any)
        return 0;               /* "0x" with no digits: not the hex form */
    if (s[i] == 'p' || s[i] == 'P') {
        int j = i + 1, eneg = 0, ed = 0;
        long ev = 0;
        if (s[j] == '+') {
            j++;
        } else if (s[j] == '-') {
            eneg = 1;
            j++;
        }
        while (s[j] >= '0' && s[j] <= '9') {
            if (ev < 30000)
                ev = ev * 10 + (s[j] - '0');
            j++;
            ed = 1;
        }
        if (ed) {
            if (eneg)
                ev = -ev;
            e2 += ev;
            i = j;
        }
    }
    /* normalize: fold trailing zero bits of the mantissa into the
     * exponent so the renderer sees an odd coefficient */
    while (m != 0 && (m & 1) == 0) {
        m >>= 1;
        e2++;
    }
    *negp = neg;
    *mp = m;
    *e2p = e2;
    *stickyp = sticky;
    return (size_t)i;
}

/* ------------------------------------------------------------------ */
/* Exact decimal expansion of m * 2^e2.  A small local bignum (the
 * shared conv/bignum.h is sized for binary printf, not for the ~48000
 * bits of 5^20650 needed here). */

#define DBN_LIMBS 1600          /* 51200 bits; need ~48100 */

typedef struct {
    int n;                      /* significant limbs, 0 = value 0 */
    unsigned int l[DBN_LIMBS];
} dbn_t;

static void dbn_from_u64(dbn_t *b, unsigned long long v)
{
    b->n = 0;
    while (v) {
        b->l[b->n++] = (unsigned)v;
        v >>= 32;
    }
}

static void dbn_mul_small(dbn_t *b, unsigned m)
{
    unsigned long long carry = 0;
    int i;
    for (i = 0; i < b->n; i++) {
        unsigned long long v = (unsigned long long)b->l[i] * m + carry;
        b->l[i] = (unsigned)v;
        carry = v >> 32;
    }
    while (carry && b->n < DBN_LIMBS) {
        b->l[b->n++] = (unsigned)carry;
        carry >>= 32;
    }
}

static void dbn_shl(dbn_t *b, int bits)
{
    int lw = bits >> 5, sh = bits & 31, i, oldn = b->n;
    unsigned long long carry = 0;

    if (bits == 0 || b->n == 0)
        return;
    b->n = oldn + lw + 1;
    if (b->n > DBN_LIMBS)
        b->n = DBN_LIMBS;
    for (i = oldn - 1; i >= 0; i--) {
        unsigned long long v = ((unsigned long long)b->l[i] << sh) | carry;
        b->l[i + lw] = (unsigned)v;
        carry = v >> 32;
    }
    if (oldn + lw < DBN_LIMBS)
        b->l[oldn + lw] = (unsigned)carry;
    while (b->n > 0 && b->l[b->n - 1] == 0)
        b->n--;
}

/* decimal digits of a bignum, most significant first; returns count */
static int dbn_to_dec(const dbn_t *b, char *out)
{
    dbn_t t = *b;
    unsigned int groups[DBN_LIMBS * 10 / 9 + 2];
    int ng = 0, nd = 0, i;

    if (t.n == 0) {
        out[0] = '0';
        return 1;
    }
    while (t.n > 0) {
        unsigned long long rem = 0;
        int j;
        for (j = t.n - 1; j >= 0; j--) {
            unsigned long long cur = (rem << 32) | t.l[j];
            t.l[j] = (unsigned)(cur / 1000000000u);
            rem = cur % 1000000000u;
        }
        while (t.n > 0 && t.l[t.n - 1] == 0)
            t.n--;
        groups[ng++] = (unsigned)rem;
    }
    {
        unsigned int g = groups[ng - 1];
        char tmp[10];
        int m = 0;
        do {
            tmp[m++] = (char)('0' + g % 10);
            g /= 10;
        } while (g);
        while (m > 0)
            out[nd++] = tmp[--m];
    }
    for (i = ng - 2; i >= 0; i--) {
        unsigned int g = groups[i];
        int k;
        for (k = 8; k >= 0; k--)
            out[nd + k] = (char)('0' + g % 10), g /= 10;
        nd += 9;
    }
    return nd;
}

int __dfp_render_hex(int neg, unsigned long long m, long e2, char *buf)
{
    dbn_t b;
    int nd, i, len = 0;

    while (m != 0 && (m & 1) == 0) {
        m >>= 1;
        e2++;
    }
    if (m == 0) {
        if (neg) {
            buf[0] = '-';
            buf[1] = '0';
            return 2;
        }
        buf[0] = '0';
        return 1;
    }
    if (e2 > 20500)
        return -1;              /* overflow: caller renders 1e999999 */
    if (e2 < -20690)
        return -2;              /* underflow: caller renders 1e-999999 */

    /* digits of the coefficient */
    dbn_from_u64(&b, m);
    if (e2 >= 0)
        dbn_shl(&b, (int)e2);
    else {
        int k = (int)(-e2);
        while (k-- > 0)
            dbn_mul_small(&b, 5);
    }
    nd = dbn_to_dec(&b, buf + 8);
    if (neg)
        buf[len++] = '-';
    for (i = 0; i < nd; i++)
        buf[len++] = buf[8 + i];
    buf[len++] = 'e';
    {
        long long v = (e2 >= 0) ? 0 : e2;
        char t[24];
        int tn = 0;
        if (v < 0) {
            buf[len++] = '-';
            v = -v;
        } else {
            buf[len++] = '+';
        }
        do {
            t[tn++] = (char)('0' + (int)(v % 10));
            v /= 10;
        } while (v);
        while (tn > 0)
            buf[len++] = t[--tn];
    }
    return len;
}
