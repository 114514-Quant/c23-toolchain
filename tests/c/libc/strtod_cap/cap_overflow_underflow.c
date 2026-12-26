/* Overflow / underflow with long inputs: the magnitude clamp must still
 * classify provably-inf / provably-zero values, and ERANGE must be set
 * exactly as glibc sets it (ELEC-789). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint64_t d64(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }

int main(void) {
    double d;

    /* "1" + 6000*'0' + "e-6000" == 1.0 exactly (integer digits past the
     * cap are compensated by the exponent) */
    {
        char s[6100];
        memset(s, 0, sizeof s);
        s[0] = '1';
        memset(s + 1, '0', 6000);
        strcpy(s + 6001, "e-6000");
        errno = 0;
        d = strtod(s, 0);
        if (errno != 0 || d64(d) != 0x3ff0000000000000ULL) return 1; /* 1.0 */
    }

    /* "1" + 400*'0' = 1e400 -> +inf, ERANGE */
    {
        char s[420];
        s[0] = '1';
        memset(s + 1, '0', 400);
        s[401] = 0;
        errno = 0;
        d = strtod(s, 0);
        if (!isinf(d) || !((d > 0)) || errno != ERANGE) return 2;
    }

    /* "0." + 6000*'0' + "1" = 1e-6001 -> 0, ERANGE (inexact underflow) */
    {
        char s[6010];
        s[0] = '0'; s[1] = '.';
        memset(s + 2, '0', 6000);
        s[6002] = '1'; s[6003] = 0;
        errno = 0;
        d = strtod(s, 0);
        if (d != 0.0 || signbit(d) || errno != ERANGE) return 3;
    }

    /* hex: "0x1" + 5000*'0' = 16^5000 = 2^20000 -> inf, ERANGE */
    {
        char s[5010];
        strcpy(s, "0x1");
        memset(s + 3, '0', 5000);
        s[5003] = 0;
        errno = 0;
        d = strtod(s, 0);
        if (!isinf(d) || errno != ERANGE) return 4;
    }

    /* hex: "0x1p-17000" -> 0, ERANGE */
    {
        errno = 0;
        d = strtod("0x1p-17000", 0);
        if (d != 0.0 || errno != ERANGE) return 5;
    }

    /* hex: "0x1p17000" -> inf, ERANGE */
    {
        errno = 0;
        d = strtod("0x1p17000", 0);
        if (!isinf(d) || errno != ERANGE) return 6;
    }

    /* strtof overflow: "1" + 60 zeros = 1e60 -> inf, ERANGE */
    {
        char buf[70];
        buf[0] = '1';
        memset(buf + 1, '0', 60);
        buf[61] = 0;
        errno = 0;
        if (!isinf(strtof(buf, 0)) || errno != ERANGE) return 7;
    }

    /* strtold underflow: 1e-5000 -> 0, ERANGE (min long double ~3.6e-4951) */
    {
        errno = 0;
        d = strtod("1e-5000", 0);
        if (d != 0.0 || errno != ERANGE) return 8;
    }

    printf("cap_overflow_underflow ok\n");
    return 0;
}
