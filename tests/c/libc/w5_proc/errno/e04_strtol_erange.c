// FEATURES: libc.errno.ERANGE libc.stdlib.strtol libc.stdlib.strtoull libc.stdlib.strtoll
// MODE: run
// EXIT: 0
#include <errno.h>
#include <stdlib.h>

/* out-of-range conversions set errno to ERANGE and clamp (C23 7.24.1.4-7). */
int main(void) {
    char *end;

    errno = 0;
    if (strtol("9223372036854775808", &end, 10) != (long)0x7FFFFFFFFFFFFFFFL) return 1;
    if (errno != ERANGE) return 2;

    errno = 0;
    if (strtoll("-99999999999999999999", &end, 10) != (long long)0x8000000000000000LL) return 3;
    if (errno != ERANGE) return 4;

    errno = 0;
    if (strtoul("18446744073709551616", &end, 10) != 0xFFFFFFFFFFFFFFFFUL) return 5;
    if (errno != ERANGE) return 6;

    errno = 0;
    if (strtoull("0xFFFFFFFFFFFFFFFFF", &end, 0) != 0xFFFFFFFFFFFFFFFFULL) return 7;
    if (errno != ERANGE) return 8;
    return 0;
}
