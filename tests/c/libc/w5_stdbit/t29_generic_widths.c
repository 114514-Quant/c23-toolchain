// FEATURES: libc.stdbit.stdc_leading_zeros libc.stdbit.stdc_leading_ones libc.stdbit.stdc_trailing_zeros libc.stdbit.stdc_trailing_ones libc.stdbit.stdc_count_zeros libc.stdbit.stdc_count_ones
// MODE: run
// EXIT: 0
// ORACLE: none
// Type-generic macros dispatch on the width of the argument (C23 N3220 §7.18.1p5):
// each of the five unsigned types must select the matching _uc/_us/_ui/_ul/_ull
// function. Expected values from §7.18 semantics; glibc 2.39 has no <stdbit.h>.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    unsigned char c = 0xf0;
    unsigned short s = 0xf000;
    unsigned int i = 0xf0000000u;
    unsigned long l = 0xf000000000000000ul;
    unsigned long long ll = 0xf000000000000000ull;
    /* leading_zeros of 0xf0..: 0 for every width (MSB set) */
    printf("%u\n", (unsigned)stdc_leading_zeros(c));
    printf("%u\n", (unsigned)stdc_leading_zeros(s));
    printf("%u\n", (unsigned)stdc_leading_zeros(i));
    printf("%u\n", (unsigned)stdc_leading_zeros(l));
    printf("%u\n", (unsigned)stdc_leading_zeros(ll));
    /* leading_ones of 0xf0..: 4 for every width */
    printf("%u\n", (unsigned)stdc_leading_ones(c));
    printf("%u\n", (unsigned)stdc_leading_ones(s));
    printf("%u\n", (unsigned)stdc_leading_ones(i));
    printf("%u\n", (unsigned)stdc_leading_ones(l));
    printf("%u\n", (unsigned)stdc_leading_ones(ll));
    /* trailing_zeros of 0xf0..: 4/12/28/60 */
    printf("%u\n", (unsigned)stdc_trailing_zeros(c));
    printf("%u\n", (unsigned)stdc_trailing_zeros(s));
    printf("%u\n", (unsigned)stdc_trailing_zeros(i));
    printf("%u\n", (unsigned)stdc_trailing_zeros(l));
    printf("%u\n", (unsigned)stdc_trailing_zeros(ll));
    /* count_ones of 0xf0..: 4 for every width; count_zeros = width - 4 */
    printf("%u\n", (unsigned)stdc_count_ones(c));
    printf("%u\n", (unsigned)stdc_count_ones(s));
    printf("%u\n", (unsigned)stdc_count_ones(i));
    printf("%u\n", (unsigned)stdc_count_ones(l));
    printf("%u\n", (unsigned)stdc_count_ones(ll));
    printf("%u\n", (unsigned)stdc_count_zeros(c));
    printf("%u\n", (unsigned)stdc_count_zeros(s));
    printf("%u\n", (unsigned)stdc_count_zeros(i));
    printf("%u\n", (unsigned)stdc_count_zeros(l));
    printf("%u\n", (unsigned)stdc_count_zeros(ll));
    return 0;
}
