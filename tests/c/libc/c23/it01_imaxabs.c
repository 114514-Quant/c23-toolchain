// FEATURES: libc.inttypes.imaxabs
// MODE: run
// EXIT: 0
#include <inttypes.h>

int main(void) {
    if (imaxabs(0) != 0) return 1;
    if (imaxabs(42) != 42) return 2;
    if (imaxabs(-42) != 42) return 3;
    if (imaxabs((intmax_t)9223372036854775807) != (intmax_t)9223372036854775807) return 4;
    if (imaxabs((intmax_t)-1) != 1) return 5;
    return 0;
}
