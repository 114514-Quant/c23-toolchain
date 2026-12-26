// FEATURES: libc.stdbit.stdc_leading_zeros libc.stdbit.stdc_count_ones libc.stdbit.stdc_bit_floor
// MODE: run
// ORACLE: none
// The type-generic macros must evaluate their argument exactly once
// (C23 N3220 §7.18.1p5: sizeof does not evaluate its operand, and the chosen
// branch calls the function once). Expected values from §7.18 semantics;
// glibc 2.39 has no <stdbit.h>.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    int k = 0;
    unsigned int i;
    unsigned long long ll;

    k = 0;
    /* argument evaluated once: k goes 0 -> 1 */
    (void)stdc_leading_zeros((unsigned char)(0x80 + k++));
    printf("%d\n", k);

    k = 0;
    (void)stdc_count_ones(0x5au + (unsigned int)k++);
    printf("%d\n", k);

    k = 0;
    ll = 0;
    (void)stdc_bit_floor(0x1234ull + (unsigned long long)(k++));
    printf("%d\n", k);

    /* the generic macro agrees with the explicit _ui call */
    i = 0x00ff0000u;
    printf("%u\n", (unsigned)stdc_leading_zeros(i) - (unsigned)stdc_leading_zeros_ui(i));
    printf("%u\n", (unsigned)stdc_bit_floor(i) - (unsigned)stdc_bit_floor_ui(i));
    return 0;
}
