// FEATURES: libc.stdbit.stdc_count_ones libc.stdbit.stdc_bit_width libc.stdbit.stdc_bit_floor libc.stdbit.stdc_bit_ceil libc.stdbit.stdc_has_single_bit libc.stdbit.stdc_leading_zeros
// MODE: run
// EXIT: 0
// The type-generic macros dispatch on the width of the argument: each of the
// five standard unsigned types reaches its own function, the argument is
// evaluated exactly once, and bit_floor/bit_ceil keep the argument's type.
#include <stdbit.h>

int main(void) {
    unsigned char uc = 0xaa;
    unsigned short us = 0xaaaa;
    unsigned int ui = 0xaaaaaaaau;
    unsigned long ul = 0xaaaaaaaaaaaaaaaaul;
    unsigned long long ull = 0xaaaaaaaaaaaaaaaaull;

    if (stdc_count_ones(uc) != 4) return 1;
    if (stdc_count_ones(us) != 8) return 2;
    if (stdc_count_ones(ui) != 16) return 3;
    if (stdc_count_ones(ul) != 32) return 4;
    if (stdc_count_ones(ull) != 32) return 5;
    if (stdc_leading_zeros(uc) != 0) return 6;
    if (stdc_leading_zeros(us) != 0) return 7;
    if (stdc_bit_width(uc) != 8) return 8;
    if (stdc_bit_width(ull) != 64) return 9;
    if (stdc_bit_floor(ui) != 0x80000000u) return 10;
    if (stdc_bit_floor(uc) != 0x80) return 11;
    if (stdc_bit_ceil(uc) != 0) return 12;          /* 0x100 does not fit in 8 bits */
    if (stdc_bit_ceil(us) != 0) return 13;          /* 0x10000 does not fit in 16 bits */
    if (stdc_bit_ceil((unsigned int)0x0000aaaau) != 0x00010000u) return 14;
    if (!stdc_has_single_bit(0x8000000000000000ull)) return 15;
    if (stdc_has_single_bit(0xaaaaaaaaaaaaaaaaul)) return 16;

    /* the argument is evaluated exactly once */
    int n = 0;
    if (stdc_count_ones((n++, uc)) != 4) return 17;
    if (n != 1) return 18;
    if (stdc_bit_ceil((n++, uc)) != 0) return 19;
    if (n != 2) return 20;
    if (stdc_leading_zeros((n++, us)) != 0) return 21;
    if (n != 3) return 22;

    /* zero and one boundaries through the generic macros */
    if (stdc_bit_width(0u) != 0) return 23;
    if (stdc_bit_floor(0ull) != 0) return 24;
    if (stdc_bit_ceil(0u) != 1u) return 25;
    if (stdc_bit_ceil(1u) != 1u) return 26;
    return 0;
}
