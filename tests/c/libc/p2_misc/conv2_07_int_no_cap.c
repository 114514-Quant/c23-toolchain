// FEATURES: libc.stdio.sscanf libc.stdint.inttypes
// MODE: run
// EXIT: 0
// Integer conversions stream the whole digit string (no fixed-length cap):
// %x consumes every hex digit of a very long field and %n counts them all,
// and a 19-digit value converts exactly into unsigned long long.
#include <stdio.h>
#include <stdint.h>

static char big[5200];

int main(void) {
    unsigned long long u = 0;
    int n = -1, i, r;

    if (sscanf("1234567890123456789", "%llu%n", &u, &n) != 1) return 1;
    if (u != 1234567890123456789ULL || n != 19) return 2;

    for (i = 0; i < 5000; i++)
        big[i] = 'f';
    big[5000] = 0;
    n = -1;
    r = sscanf(big, "%x%n", &u, &n);
    if (r != 1) return 3;
    if (n != 5000) return 4; /* every digit consumed, none dropped */

    /* a long decimal field is likewise fully consumed by %u */
    for (i = 0; i < 5000; i++)
        big[i] = '9';
    big[5000] = 0;
    n = -1;
    if (sscanf(big, "%u%n", &u, &n) != 1) return 5;
    if (n != 5000) return 6;
    return 0;
}
