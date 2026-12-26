/* dfp_dtoa.c — printf/strfrom formatting of decimal floating-point
 * values (C23 7.23.6.1 with the H/D/DD length modifiers).
 *
 * The value arrives decoded (sign, class, coefficient digits, quantum
 * exponent) so this file needs no decimal types and builds with any
 * host compiler.
 */
#include <stddef.h>
#include "../dfp_bid.h"
#include "dfp_stdio.h"

#define DDEC_MAX_PREC 15000

struct dstr {
    char *s;
    size_t cap;
    int len;
};

static void ds_putc(struct dstr *o, char c)
{
    if ((size_t)o->len < o->cap)
        o->s[o->len] = c;
    o->len++;
}

/* ------------------------------------------------------------------ */
/* Rounding.  mode is the current decimal rounding direction as
 * returned by __c23_fe_dec_getround(): 0 ties-to-even, 1 downward
 * (toward -inf), 2 upward (toward +inf), 3 toward zero, 4 ties-away. */

static int round_up_p(char next, int sticky, char last, int mode, int sign)
{
    /* Every discarded digit zero: the value is exactly representable at
     * the target precision, so no rounding mode may move it. */
    if (next == '0' && !sticky)
        return 0;
    switch (mode) {
    case 0: /* ties to even */
        if (next > '5') return 1;
        if (next < '5') return 0;
        if (sticky) return 1;   /* nonzero digits follow the 5: > half */
        return (last - '0') & 1;   /* exact half: choose the even one */
    case 1: /* downward: round toward -inf */
        return sign;
    case 2: /* upward: round toward +inf */
        return !sign;
    case 3: /* toward zero */
        return 0;
    default: /* ties away from zero */
        return next >= '5';
    }
}

/* Round value = d (n digits, no leading zeros) * 10^q to r significant
 * digits.  d must have room for one extra digit. */
static void round_sig(char *d, int *np, long long *qp, int r, int mode, int sign)
{
    int n = *np, i, up, sticky = 0;
    if (n <= r)
        return;
    for (i = r + 1; i < n; i++)
        if (d[i] != '0') {
            sticky = 1;
            break;
        }
    up = round_up_p(d[r], sticky, d[r - 1], mode, sign);
    *qp += (long long)(n - r);   /* quantum coarsens when digits are dropped */
    if (!up) {
        *np = r;
        return;
    }
    i = r - 1;
    while (i >= 0 && d[i] == '9')
        d[i--] = '0';
    if (i >= 0) {
        d[i]++;
    } else {
        /* all nines: 1 followed by r-1 zeros, exponent +1 */
        int k;
        for (k = r - 1; k > 0; k--)
            d[k] = '0';
        d[0] = '1';
        (*qp)++;
    }
    *np = r;
}

/* Round value = d (n digits, nonzero) * 10^q so that at most P digits
 * remain right of the decimal point.  The result may become zero or
 * exactly 1e-P. */
static void round_frac(char *d, int *np, long long *qp, int P, int mode, int sign)
{
    int n = *np, ipos, j, i, up, sticky = 0;
    long long q = *qp;

    ipos = n + q;               /* digits left of the point (may be <= 0) */
    j = ipos + P;               /* index in d of first dropped digit */
    if (j < 0) {
        /* the whole value lies below the last kept place */
        if ((mode == 2 && !sign) || (mode == 1 && sign)) {
            d[0] = '1';
            *np = 1;
            *qp = -P;
        } else {
            d[0] = '0';
            d[1] = 0;
            *np = 1;
            *qp = 0;
        }
        return;
    }
    if (j >= n)
        return;                 /* nothing to round */
    *qp += (long long)(n - j);  /* kept digits now carry the quantum */
    for (i = j + 1; i < n; i++) /* sticky: any nonzero digit after d[j] */
        if (d[i] != '0') {
            sticky = 1;
            break;
        }
    up = round_up_p(d[j], sticky, j > 0 ? d[j - 1] : '0', mode, sign);
    if (!up) {
        if (j == 0) {
            d[0] = '0';
            d[1] = 0;
            *np = 1;
            *qp = 0;
        } else {
            *np = j;
        }
        return;
    }
    if (j == 0) {
        d[0] = '1';
        *np = 1;
        *qp = -P;
        return;
    }
    i = j - 1;
    while (i >= 0 && d[i] == '9')
        d[i--] = '0';
    if (i < 0) {
        /* carry out of the leading digit: 1 followed by j zeros */
        int k;
        for (k = j; k > 0; k--)
            d[k] = '0';
        d[0] = '1';
        *np = j + 1;            /* q unchanged */
    } else {
        d[i]++;
        *np = j;
    }
}

/* ------------------------------------------------------------------ */
/* Emitters.  The value is d (n digits, no leading zeros, "0" for zero)
 * scaled by 10^q. */

/* fixed notation with P fraction digits */
static void emit_f(struct dstr *o, const char *d, int n, long long q, int P, int alt)
{
    long long ipos, idx, m, i;
    int k;

    if (d[0] == '0')
        ipos = 1;
    else
        ipos = n + q;
    if (ipos <= 0) {
        ds_putc(o, '0');
    } else {
        m = ipos < n ? ipos : n;
        for (i = 0; i < m; i++)
            ds_putc(o, d[i]);
        for (i = m; i < ipos; i++)
            ds_putc(o, '0');
    }
    if (P > 0 || alt)
        ds_putc(o, '.');
    for (k = 1; k <= P; k++) {
        idx = ipos + k - 1;
        ds_putc(o, (idx < 0 || idx >= n) ? '0' : d[idx]);
    }
}

/* scientific notation: d[0] . d[1..R-1] e X */
static void emit_e(struct dstr *o, const char *d, int n, int R, long long X,
                   int alt, int upper, int mindig)
{
    char b[24];
    int k, t;
    long long v;

    ds_putc(o, d[0]);
    if (R > 1 || alt) {
        ds_putc(o, '.');
        for (k = 1; k < R; k++)
            ds_putc(o, (k < n) ? d[k] : '0');
    }
    ds_putc(o, upper ? 'E' : 'e');
    if (X < 0) {
        ds_putc(o, '-');
        X = -X;
    } else {
        ds_putc(o, '+');
    }
    t = 0;
    v = X;
    do {
        b[t++] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v);
    while (t < mindig)
        b[t++] = '0';
    while (t > 0)
        ds_putc(o, b[--t]);
}

/* drop trailing zeros (and a trailing '.') from the mantissa of the
 * written body; the exponent of scientific notation is left intact */
static void ds_strip(struct dstr *o)
{
    int mark = -1;      /* position of the exponent marker, if any */
    int end, i, dot = -1;
    for (i = 0; i < o->len; i++)
        if (o->s[i] == 'e' || o->s[i] == 'E') {
            mark = i;
            break;
        }
    end = (mark >= 0) ? mark : o->len;
    for (i = end - 1; i >= 0; i--)
        if (o->s[i] == '.') {
            dot = i;
            break;
        }
    if (dot < 0)
        return;
    while (end > 0 && o->s[end - 1] == '0')
        end--;
    if (end > 0 && o->s[end - 1] == '.')
        end--;
    if (mark >= 0) {
        if (end < mark) {
            int tail = o->len - mark;   /* marker + sign + exponent */
            for (i = 0; i < tail; i++)
                o->s[end + i] = o->s[mark + i];
            o->len = end + tail;
        }
    } else {
        o->len = end;
    }
}

int __c23_dfp_format(char *out, size_t cap, const __c23_dfp_info_t *info,
                     int conv, int prec, int alt, int upper, int ptype)
{
    struct dstr o;
    char d[40];
    int n, i, mode;
    long long q, X;

    o.s = out;
    o.cap = cap;
    o.len = 0;
    n = info->ndigits;
    if (n > 35)
        n = 35;
    for (i = 0; i < n; i++)
        d[i] = info->digits[i];
    d[n] = 0;
    q = info->exp;
    mode = __c23_fe_dec_getround();

    if (prec > DDEC_MAX_PREC)
        prec = DDEC_MAX_PREC;

    if (conv == 'a' || conv == 'A') {
        /* C23 7.23.6.1: for a/A with H/D/DD an explicit precision P is
         * honored only when 0 < P < p; otherwise (P == 0 or P >= p or
         * no precision) the value is formatted by the default rule. */
        if (prec > 0 && prec < ptype && d[0] != '0')
            round_sig(d, &n, &q, prec, mode, info->sign);
        if (d[0] == '0')
            X = q;
        else
            X = q + n - 1;
        if (q <= 0 && q >= -(n + 5))
            emit_f(&o, d, n, q, (int)(-q), alt);
        else
            emit_e(&o, d, n, n, X, alt, upper, 1);
    } else if (conv == 'f' || conv == 'F') {
        /* C23 (TS 18661): for decimal floating types a missing precision
         * means the exact representation, i.e. the quantum. */
        int P = (prec < 0) ? ((q < 0) ? (int)(-q) : 0) : prec;
        round_frac(d, &n, &q, P, mode, info->sign);
        emit_f(&o, d, n, q, P, alt);
    } else if (conv == 'e' || conv == 'E') {
        int P;
        if (prec < 0)
            P = (info->cls == 0) ? ((q < 0) ? (int)(-q) : 0) : n - 1;
        else
            P = prec;
        if (d[0] != '0')
            round_sig(d, &n, &q, P + 1, mode, info->sign);
        X = (d[0] == '0') ? 0 : (long long)(q + n - 1);
        emit_e(&o, d, n, P + 1, X, alt, upper, 2);
    } else { /* g / G */
        int P = (prec < 0) ? 6 : (prec == 0 ? 1 : prec);
        if (d[0] != '0')
            round_sig(d, &n, &q, P, mode, info->sign);
        X = (d[0] == '0') ? 0 : (long long)(q + n - 1);
        if (X < -4 || X >= P) {
            emit_e(&o, d, n, P, X, alt, upper, 2);
            if (!alt)
                ds_strip(&o);
        } else {
            emit_f(&o, d, n, q, (int)(P - 1 - X), alt);
            if (!alt)
                ds_strip(&o);
        }
    }
    return o.len;
}
