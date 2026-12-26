// FEATURES: libc.stdbit.stdc_bit_floor_ul libc.stdbit.stdc_bit_floor_ull
// MODE: run
// EXIT: 0
// ORACLE: none
// stdc_bit_floor: widths 64/64; expected values from C23 (N3220) §7.18 semantics;
// glibc 2.39 has no <stdbit.h>, so no gcc oracle is available for this header.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x0ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x1ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x2ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x3ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x18ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0xfull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0xf0ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0xfffffffffffffffeull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x8000000000000000ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0x5555555555555555ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0xaaaaaaaaaaaaaaaaull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ul(0xffffffffffffffffull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x0ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x1ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x2ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x3ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x18ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0xfull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0xf0ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0xfffffffffffffffeull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x8000000000000000ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0x5555555555555555ull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0xaaaaaaaaaaaaaaaaull));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ull(0xffffffffffffffffull));
    return 0;
}
