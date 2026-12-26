/* inttypes.c — <inttypes.h> greatest-width integer functions. C23 §7.8.2.
 *
 * imaxabs / imaxdiv: plain arithmetic; the INTMAX_MIN / -1 corner avoids the
 * trapping hardware division by wrapping like two's complement would.
 *
 * strtoimax / strtoumax: same semantics as strtol / strtoul but with the
 * intmax_t / uintmax_t result range (here 64-bit, LP64).  Accumulates the
 * unsigned magnitude, clamps on overflow with errno = ERANGE, and points
 * *endptr past the last digit consumed (or to nptr when none was).
 *
 * wcstoimax / wcstoumax: the same parser over wchar_t (UTF-32, int) text.
 */
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stddef.h>

/* ---- §7.8.1 imaxabs / imaxdiv ---- */

intmax_t imaxabs(intmax_t j)
{
    return j < 0 ? -j : j;
}

imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom)
{
    imaxdiv_t r;
    if (numer == INTMAX_MIN && denom == -1) {
        r.quot = INTMAX_MIN;
        r.rem = 0;
        return r;
    }
    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}

/* ---- shared narrow-string scanner ---- */

static int c_isspace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

static int c_digit(char c, int base)
{
    int v;
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'a' && c <= 'z') v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'Z') v = c - 'A' + 10;
    else return -1;
    if (v >= base) return -1;
    return v;
}

/* Scan an unsigned magnitude.  Returns the end pointer, sets *any when a
 * digit was consumed, *ovf when the value exceeded ULLONG_MAX. */
static const char *scan_u(const char *p, int base, unsigned long long *val, int *any,
                          int *ovf)
{
    unsigned long long acc = 0;
    *any = 0;
    *ovf = 0;
    for (;;) {
        int d = c_digit(*p, base);
        if (d < 0) break;
        *any = 1;
        if (!*ovf) {
            if (acc > (ULLONG_MAX - (unsigned long long)d) / (unsigned long long)base)
                *ovf = 1;
            else
                acc = acc * (unsigned long long)base + (unsigned long long)d;
        }
        p++;
    }
    *val = acc;
    return p;
}

/* Shared prefix parse: sign, optional 0x/0X (base 16 or 0), digits.
 * Returns the magnitude; *neg is the sign; *ovf the overflow flag. */
static unsigned long long strtox(const char *restrict nptr, char **restrict endptr,
                                 int base, int *neg, int *ovf)
{
    const char *p = nptr;
    unsigned long long val;
    int any;

    *neg = 0;
    *ovf = 0;
    if (endptr) *endptr = (char *)nptr;
    if (base != 0 && (base < 2 || base > 36)) {
        /* C23 7.8.1.4: if base is invalid, there is no conversion — return 0,
         * leave *endptr at nptr and set errno to EINVAL (same as strtol). */
        errno = EINVAL;
        return 0;
    }

    while (c_isspace(*p)) p++;
    if (*p == '+' || *p == '-') {
        *neg = (*p == '-');
        p++;
    }
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') &&
        c_digit(p[2], 16) >= 0) {
        p += 2;
        base = 16;
    } else if ((base == 0 || base == 2) && p[0] == '0' && (p[1] == 'b' || p[1] == 'B') &&
               c_digit(p[2], 2) >= 0) {
        /* C23 7.8.1.4: base 0 / 2 also accept a 0b/0B binary prefix. */
        p += 2;
        base = 2;
    } else if (base == 0) {
        base = (*p == '0') ? 8 : 10;
    }

    p = scan_u(p, base, &val, &any, ovf);
    if (!any) {
        /* no digits: the whole prefix, including the sign, is unconsumed */
        if (endptr) *endptr = (char *)nptr;
        *ovf = 0;
        return 0;
    }
    if (endptr) *endptr = (char *)p;
    return val;
}

intmax_t strtoimax(const char *restrict nptr, char **restrict endptr, int base)
{
    int neg, ovf;
    unsigned long long v = strtox(nptr, endptr, base, &neg, &ovf);
    if (ovf || (neg && v > (unsigned long long)INTMAX_MAX + 1ull) ||
        (!neg && v > (unsigned long long)INTMAX_MAX)) {
        errno = ERANGE;
        return neg ? INTMAX_MIN : INTMAX_MAX;
    }
    return neg ? (intmax_t)(0ull - v) : (intmax_t)v;
}

uintmax_t strtoumax(const char *restrict nptr, char **restrict endptr, int base)
{
    int neg, ovf;
    unsigned long long v = strtox(nptr, endptr, base, &neg, &ovf);
    if (ovf) {
        errno = ERANGE;
        return UINTMAX_MAX;
    }
    return neg ? (uintmax_t)(0ull - v) : (uintmax_t)v;
}

/* ---- wide-string variants (wchar_t is UTF-32 int on this target) ---- */

static int w_isspace(wchar_t c)
{
    return c == L' ' || c == L'\t' || c == L'\n' || c == L'\v' || c == L'\f' ||
           c == L'\r';
}

static int w_digit(wchar_t c, int base)
{
    int v;
    if (c >= L'0' && c <= L'9') v = (int)(c - L'0');
    else if (c >= L'a' && c <= L'z') v = (int)(c - L'a') + 10;
    else if (c >= L'A' && c <= L'Z') v = (int)(c - L'A') + 10;
    else return -1;
    if (v >= base) return -1;
    return v;
}

static const wchar_t *w_scan_u(const wchar_t *p, int base, unsigned long long *val,
                               int *any, int *ovf)
{
    unsigned long long acc = 0;
    *any = 0;
    *ovf = 0;
    for (;;) {
        int d = w_digit(*p, base);
        if (d < 0) break;
        *any = 1;
        if (!*ovf) {
            if (acc > (ULLONG_MAX - (unsigned long long)d) / (unsigned long long)base)
                *ovf = 1;
            else
                acc = acc * (unsigned long long)base + (unsigned long long)d;
        }
        p++;
    }
    *val = acc;
    return p;
}

/* Shared wide prefix parse; same shape as strtox. */
static unsigned long long wcstox(const wchar_t *restrict nptr,
                                 wchar_t **restrict endptr, int base, int *neg,
                                 int *ovf)
{
    const wchar_t *p = nptr;
    unsigned long long val;
    int any;

    *neg = 0;
    *ovf = 0;
    if (endptr) *endptr = (wchar_t *)nptr;
    if (base != 0 && (base < 2 || base > 36)) {
        /* Invalid base: no conversion, *endptr stays at nptr, errno = EINVAL
         * (same as the narrow strtox above). */
        errno = EINVAL;
        return 0;
    }

    while (w_isspace(*p)) p++;
    if (*p == L'+' || *p == L'-') {
        *neg = (*p == L'-');
        p++;
    }
    if ((base == 0 || base == 16) && p[0] == L'0' && (p[1] == L'x' || p[1] == L'X') &&
        w_digit(p[2], 16) >= 0) {
        p += 2;
        base = 16;
    } else if ((base == 0 || base == 2) && p[0] == L'0' && (p[1] == L'b' || p[1] == L'B') &&
               w_digit(p[2], 2) >= 0) {
        /* C23 7.30.1.5: base 0 / 2 also accept a 0b/0B binary prefix. */
        p += 2;
        base = 2;
    } else if (base == 0) {
        base = (*p == L'0') ? 8 : 10;
    }

    p = w_scan_u(p, base, &val, &any, ovf);
    if (!any) {
        if (endptr) *endptr = (wchar_t *)nptr;
        *ovf = 0;
        return 0;
    }
    if (endptr) *endptr = (wchar_t *)p;
    return val;
}

intmax_t wcstoimax(const wchar_t *restrict nptr, wchar_t **restrict endptr, int base)
{
    int neg, ovf;
    unsigned long long v = wcstox(nptr, endptr, base, &neg, &ovf);
    if (ovf || (neg && v > (unsigned long long)INTMAX_MAX + 1ull) ||
        (!neg && v > (unsigned long long)INTMAX_MAX)) {
        errno = ERANGE;
        return neg ? INTMAX_MIN : INTMAX_MAX;
    }
    return neg ? (intmax_t)(0ull - v) : (intmax_t)v;
}

uintmax_t wcstoumax(const wchar_t *restrict nptr, wchar_t **restrict endptr, int base)
{
    int neg, ovf;
    unsigned long long v = wcstox(nptr, endptr, base, &neg, &ovf);
    if (ovf) {
        errno = ERANGE;
        return UINTMAX_MAX;
    }
    return neg ? (uintmax_t)(0ull - v) : (uintmax_t)v;
}
