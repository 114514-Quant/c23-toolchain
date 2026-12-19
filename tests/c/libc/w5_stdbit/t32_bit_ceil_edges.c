// FEATURES: libc.stdbit.stdc_bit_ceil
// MODE: run
// EXIT: 0
// ORACLE: none
// stdc_bit_ceil edges (C23 N3220 §7.18.16): x<=1 gives 1; when the next power
// of two is not representable in the return type the result is 0.
// glibc 2.39 has no <stdbit.h>, so no gcc oracle is available.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    /* unsigned char: 0x81 needs 2^8, not representable -> 0 */
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_uc(0x81));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_uc(0x80));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_uc(0x7f));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_uc(0x0));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_uc(0x1));
    /* unsigned short: 0x8001 -> 0 */
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_us(0x8001));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_us(0x8000));
    /* 32-bit and 64-bit edges through the type-generic macro */
    printf("%llu\n", (unsigned long long)stdc_bit_ceil(0x80000001u));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil(0x40000001u));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_ull(0x8000000000000001ull));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_ull(0x8000000000000000ull));
    printf("%llu\n", (unsigned long long)stdc_bit_ceil_ull(0x4000000000000001ull));
    return 0;
}
