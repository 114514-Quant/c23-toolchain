/* strfrom_dfp.c — strfromd32/64/128 (C23 7.24.1.3).
 *
 * The format string is "%" [precision] {a,A,e,E,f,F,g,G}; the conversion
 * behaves like the corresponding printf conversion with the H/D/DD
 * length modifiers. */
#include <stddef.h>
#include <string.h>

#include "../dfp_bid.h"
#include "dfp_stdio.h"

#ifdef __DEC32_MANT_DIG__

/* parse "%" [flags] [width] [.precision] conv; returns the conversion
 * letter (lowercased) or 0 when the format does not name a supported
 * conversion.  *precp receives the precision, -1 when absent. */
static int parse_fmt(const char *format, int *precp)
{
    const char *f = format;
    int prec = -1, conv;

    if (*f != '%')
        return 0;
    f++;
    while (*f == '-' || *f == '+' || *f == ' ' || *f == '#' || *f == '0' ||
           *f == '\'')
        f++;
    while (*f >= '0' && *f <= '9')
        f++;
    if (*f == '.') {
        f++;
        prec = 0;
        while (*f >= '0' && *f <= '9')
            prec = prec * 10 + (*f++ - '0');
    }
    switch (*f) {
    case 'a':
    case 'A':
    case 'e':
    case 'E':
    case 'f':
    case 'F':
    case 'g':
    case 'G':
        conv = *f | 0x20;
        f++;
        break;
    default:
        return 0;
    }
    if (*f != '\0')
        return 0; /* exactly one conversion, nothing else */
    *precp = prec;
    return conv;
}

static int snfmt(char *s, size_t n, const char *format,
                 const __c23_dfp_info_t *info, int ptype)
{
    int conv, prec = -1, sgn, bl, upper;
    size_t cap, k;
    char *orig = s;

    conv = parse_fmt(format, &prec);
    if (!conv)
        conv = 'g'; /* malformed format: undefined; pick something sane */
    upper = (conv >= 'A' && conv <= 'Z');
    conv |= 0x20;
    sgn = info->sign;
    if (n > 0) {
        cap = n - 1;
        if (sgn && cap > 0) {
            *s++ = '-';
            cap--;
        }
    } else {
        cap = 0;
    }
    bl = __c23_dfp_format(s, cap, info, conv, prec, 0, upper, ptype);
    if (n > 0) {
        size_t total = (size_t)sgn + (size_t)bl;
        k = total < n - 1 ? total : n - 1;
        orig[k] = 0;
    }
    return sgn + bl;
}

int strfromd32(char *s, size_t n, const char *format, _Decimal32 fp)
{
    __c23_dfp_info_t info;
    __c23_bid32_t bits;
    memcpy(&bits, &fp, sizeof bits);
    __c23_bid32_decode(&info, bits);
    return snfmt(s, n, format, &info, 7);
}

int strfromd64(char *s, size_t n, const char *format, _Decimal64 fp)
{
    __c23_dfp_info_t info;
    __c23_bid64_t bits;
    memcpy(&bits, &fp, sizeof bits);
    __c23_bid64_decode(&info, bits);
    return snfmt(s, n, format, &info, 16);
}

int strfromd128(char *s, size_t n, const char *format, _Decimal128 fp)
{
    __c23_dfp_info_t info;
    __c23_bid128_t bits;
    memcpy(&bits, &fp, sizeof bits);
    __c23_bid128_decode(&info, &bits);
    return snfmt(s, n, format, &info, 34);
}

#endif /* __DEC32_MANT_DIG__ */
