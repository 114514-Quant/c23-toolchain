// FEATURES: libc.stdckdint.ckd_add libc.stdckdint.ckd_mul
// MODE: run
// EXIT: 0
// Unsigned overflow wraps modulo 2^N and reports true.
#include <stdckdint.h>

int main(void) {
    unsigned u;
    if (!ckd_add(&u, 4294967295u, 1u)) return 1;
    if (u != 0) return 2;
    if (ckd_add(&u, 4294967295u, 0u)) return 3;
    if (u != 4294967295u) return 4;

    unsigned long long ul;
    if (!ckd_mul(&ul, 18446744073709551615u, 2u)) return 5;
    if (ul != 18446744073709551614u) return 6;
    if (ckd_mul(&ul, 4294967295u, 4294967295u)) return 7;
    if (ul != 18446744065119617025u) return 8; /* (2^32-1)^2 */
    return 0;
}
