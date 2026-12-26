// FEATURES: libc.inttypes.strtoumax
// MODE: run
// EXIT: 0
// Out-of-range conversion returns UINTMAX_MAX and sets errno to ERANGE.
#include <inttypes.h>
#include <errno.h>

int main(void) {
    char *end = 0;
    if (strtoumax("42", 0, 10) != 42) return 1;
    if (strtoumax("18446744073709551615", 0, 10) != 18446744073709551615u) return 2;
    if (strtoumax("ffffffffffffffff", &end, 16) != 18446744073709551615u) return 3;
    if (strtoumax("  +7", &end, 10) != 7) return 4;
    errno = 0;
    if (strtoumax("18446744073709551616", 0, 10) != 18446744073709551615u) return 5;
    if (errno != ERANGE) return 6;
    errno = 0;
    if (strtoimax("99999999999999999999999", 0, 10) != (intmax_t)9223372036854775807) return 7;
    if (errno != ERANGE) return 8;
    return 0;
}
