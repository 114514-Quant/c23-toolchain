/* strtol / strtoll / strtoul / strtoull / atoi / atol / atoll.
 *
 * Standard C23 semantics: optional whitespace, optional sign, optional 0x/0X
 * prefix (base 16 or 0), digits valid in the base.  *endptr points past the
 * last consumed digit, or to nptr when no conversion was performed.  On
 * overflow the result is clamped to the range extreme and errno = ERANGE.
 */
#include <errno.h>
#include <stdlib.h>
#include <limits.h>
#include <stddef.h>

static int is_cspace(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' || c == '\r';
}

static int digit_val(char c, int base) {
    int v;
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'a' && c <= 'z') v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'Z') v = c - 'A' + 10;
    else return -1;
    if (v >= base) return -1;
    return v;
}

/* Scan an unsigned integer in the given base.  Returns the end pointer (past
 * the last digit) and reports whether any digit was consumed and whether the
 * value exceeded ULLONG_MAX. */
static const char *scan_uint(const char *p, int base, unsigned long long *val, int *any,
                             int *overflow) {
    unsigned long long acc = 0;
    *any = 0;
    *overflow = 0;
    for (;;) {
        int d = digit_val(*p, base);
        if (d < 0) break;
        *any = 1;
        if (!*overflow) {
            /* acc * base + d > ULLONG_MAX ? */
            if (acc > (ULLONG_MAX - (unsigned long long)d) / (unsigned long long)base)
                *overflow = 1;
            else
                acc = acc * (unsigned long long)base + (unsigned long long)d;
        }
        p++;
    }
    *val = acc;
    return p;
}

/* Shared worker: parses and returns the raw magnitude; *neg is the sign. */
static unsigned long long strtox(const char *restrict nptr, char **restrict endptr, int base,
                                 int *neg, int *overflow) {
    const char *p = nptr, *digits_start;
    unsigned long long val;
    int any, ovf;

    *neg = 0;
    if (endptr) *endptr = (char *)nptr; /* no conversion yet */
    if (base != 0 && (base < 2 || base > 36)) {
        *overflow = 0; /* callers read it even when no conversion happened */
        errno = EINVAL;
        return 0;
    }

    while (is_cspace(*p)) p++;
    if (*p == '+' || *p == '-') {
        *neg = (*p == '-');
        p++;
    }
    digits_start = p;

    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') &&
        digit_val(p[2], 16) >= 0) {
        p += 2;
        base = 16;
    } else if ((base == 0 || base == 2) && p[0] == '0' && (p[1] == 'b' || p[1] == 'B') &&
               digit_val(p[2], 2) >= 0) {
        p += 2;
        base = 2;
    } else if (base == 0) {
        base = (*p == '0') ? 8 : 10;
    }

    p = scan_uint(p, base, &val, &any, &ovf);
    if (!any) {
        /* no digits: the whole prefix (including sign) is unconsumed */
        if (endptr) *endptr = (char *)nptr;
        *overflow = 0;
        return 0;
    }
    *overflow = ovf;
    if (endptr) *endptr = (char *)p;
    (void)digits_start;
    return val;
}

long strtol(const char *restrict nptr, char **restrict endptr, int base) {
    int neg, ovf;
    unsigned long long v = strtox(nptr, endptr, base, &neg, &ovf);
    if (ovf || (neg && v > (unsigned long long)LONG_MAX + 1ull) ||
        (!neg && v > (unsigned long long)LONG_MAX)) {
        errno = ERANGE;
        return neg ? LONG_MIN : LONG_MAX;
    }
    if (neg) return (long)(0ull - v);
    return (long)v;
}

long long strtoll(const char *restrict nptr, char **restrict endptr, int base) {
    int neg, ovf;
    unsigned long long v = strtox(nptr, endptr, base, &neg, &ovf);
    if (ovf || (neg && v > (unsigned long long)LLONG_MAX + 1ull) ||
        (!neg && v > (unsigned long long)LLONG_MAX)) {
        errno = ERANGE;
        return neg ? LLONG_MIN : LLONG_MAX;
    }
    if (neg) return (long long)(0ull - v);
    return (long long)v;
}

unsigned long strtoul(const char *restrict nptr, char **restrict endptr, int base) {
    int neg, ovf;
    unsigned long long v = strtox(nptr, endptr, base, &neg, &ovf);
    if (ovf) {
        errno = ERANGE;
        return ULONG_MAX;
    }
    if (neg) return (unsigned long)(0ull - v);
    return (unsigned long)v;
}

unsigned long long strtoull(const char *restrict nptr, char **restrict endptr, int base) {
    int neg, ovf;
    unsigned long long v = strtox(nptr, endptr, base, &neg, &ovf);
    if (ovf) {
        errno = ERANGE;
        return ULLONG_MAX;
    }
    if (neg) return 0ull - v;
    return v;
}

int atoi(const char *nptr) {
    return (int)strtol(nptr, (char **)0, 10);
}

long atol(const char *nptr) {
    return strtol(nptr, (char **)0, 10);
}

long long atoll(const char *nptr) {
    return strtoll(nptr, (char **)0, 10);
}
