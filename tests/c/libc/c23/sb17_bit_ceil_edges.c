// FEATURES: libc.stdbit.stdc_bit_ceil libc.stdbit.stdc_bit_ceil_uc libc.stdbit.stdc_bit_ceil_us libc.stdbit.stdc_bit_ceil_ui libc.stdbit.stdc_bit_ceil_ul libc.stdbit.stdc_bit_ceil_ull
// MODE: run
// EXIT: 0
// stdc_bit_ceil edges: 0 maps to 1; an exact power of two maps to itself;
// the next power of two beyond the width of the type maps to 0.
#include <stdbit.h>

int main(void) {
    if (stdc_bit_ceil_uc(0) != 1) return 1;
    if (stdc_bit_ceil_us(0) != 1) return 2;
    if (stdc_bit_ceil_ui(0) != 1) return 3;
    if (stdc_bit_ceil_ul(0) != 1) return 4;
    if (stdc_bit_ceil_ull(0) != 1) return 5;
    if (stdc_bit_ceil_uc(1) != 1) return 6;
    if (stdc_bit_ceil_ull(1) != 1) return 7;
    if (stdc_bit_ceil_uc(0x80) != 0x80) return 8;
    if (stdc_bit_ceil_uc(0x81) != 0) return 9;
    if (stdc_bit_ceil_us(0x8000) != 0x8000) return 10;
    if (stdc_bit_ceil_us(0x8001) != 0) return 11;
    if (stdc_bit_ceil_ui(0x80000000u) != 0x80000000u) return 12;
    if (stdc_bit_ceil_ui(0x80000001u) != 0) return 13;
    if (stdc_bit_ceil_ul(0x8000000000000000ul) != 0x8000000000000000ul) return 14;
    if (stdc_bit_ceil_ul(0x8000000000000001ul) != 0) return 15;
    if (stdc_bit_ceil_ull(0x8000000000000000ull) != 0x8000000000000000ull) return 16;
    if (stdc_bit_ceil_ull(0x8000000000000001ull) != 0) return 17;
    if (stdc_bit_ceil_uc(0xff) != 0) return 18;
    if (stdc_bit_ceil_ull(0xffffffffffffffffull) != 0) return 19;
    return 0;
}
