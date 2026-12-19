// FEATURES: libc.stdbit.stdc_first_trailing_zero_ul libc.stdbit.stdc_first_trailing_zero_ull
// MODE: run
// EXIT: 0
// ORACLE: none
// stdc_first_trailing_zero: widths 64/64; expected values from C23 (N3220) §7.18 semantics;
// glibc 2.39 has no <stdbit.h>, so no gcc oracle is available for this header.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x0ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x1ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x2ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x3ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x18ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0xfull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0xf0ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0xfffffffffffffffeull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x8000000000000000ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0x5555555555555555ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0xaaaaaaaaaaaaaaaaull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ul(0xffffffffffffffffull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x0ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x1ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x2ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x3ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x18ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0xfull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0xf0ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0xfffffffffffffffeull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x8000000000000000ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0x5555555555555555ull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0xaaaaaaaaaaaaaaaaull));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ull(0xffffffffffffffffull));
    return 0;
}
