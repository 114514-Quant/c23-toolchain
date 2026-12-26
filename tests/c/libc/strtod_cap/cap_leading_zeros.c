/* Leading zeros are positionally free: they must not count against the
 * digit caps and must not need exponent compensation (ELEC-789). */
// FEATURES: libc.stdlib.strtod libc.stdlib.strtof libc.stdlib.strtold
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

static uint64_t d64(double d) { uint64_t u; memcpy(&u, &d, 8); return u; }

int main(void) {
    double d;

    /* 0.000...1e6001 (6000 zeros) == 1.0: the 6000 leading fraction zeros
     * shift the exponent, the '1' is the only significant digit */
    {
        char s[6100];
        size_t n = 0;
        s[n++] = '0'; s[n++] = '.';
        memset(s + n, '0', 6000); n += 6000;
        strcpy(s + n, "1e6001");
        if (d64(strtod(s, 0)) != 0x3ff0000000000000ULL) return 1; /* 1.0 */
    }

    /* 0x0.000...1p4004 (1000 zeros) == 1.0: 1000 hex zeros = 4000 bits */
    {
        char s[1100];
        size_t n = 0;
        s[n++] = '0'; s[n++] = 'x'; s[n++] = '0'; s[n++] = '.';
        memset(s + n, '0', 1000); n += 1000;
        strcpy(s + n, "1p4004");
        if (d64(strtod(s, 0)) != 0x3ff0000000000000ULL) return 2; /* 1.0 */
    }

    /* integer-part leading zeros: 000...1 (6000 zeros) == 1.0 */
    {
        char s[6100];
        memset(s, '0', 6000);
        s[6000] = '1'; s[6001] = 0;
        if (d64(strtod(s, 0)) != 0x3ff0000000000000ULL) return 3; /* 1.0 */
    }

    /* leading zeros then a huge value: 0.000...1e6400 overflows to inf */
    {
        char b[6200];
        size_t n = 0;
        b[n++] = '0'; b[n++] = '.';
        memset(b + n, '0', 6000); n += 6000;
        strcpy(b + n, "1e6400");
        errno = 0;
        d = strtod(b, 0);
        if (!isinf(d) || errno != ERANGE) return 4;
    }

    printf("cap_leading_zeros ok\n");
    return 0;
}
