// FEATURES: libc.stdbit.stdc_trailing_zeros libc.stdbit.stdc_trailing_zeros_uc libc.stdbit.stdc_trailing_zeros_us libc.stdbit.stdc_trailing_zeros_ui libc.stdbit.stdc_trailing_zeros_ul libc.stdbit.stdc_trailing_zeros_ull
// MODE: run
// EXIT: 0
// stdc_trailing_zeros: all five widths and the type-generic macro,
// boundary values 0, all-ones, 1, high bit, alternating, 0x18.
#include <stdbit.h>

int main(void) {
    if (stdc_trailing_zeros_uc(0x00) != 8) return 1;
    if (stdc_trailing_zeros_uc(0xff) != 0) return 2;
    if (stdc_trailing_zeros_uc(0x01) != 0) return 3;
    if (stdc_trailing_zeros_uc(0x80) != 7) return 4;
    if (stdc_trailing_zeros_uc(0xaa) != 1) return 5;
    if (stdc_trailing_zeros_uc(0x18) != 3) return 6;
    if (stdc_trailing_zeros_us(0x0000) != 16) return 7;
    if (stdc_trailing_zeros_us(0xffff) != 0) return 8;
    if (stdc_trailing_zeros_us(0x0001) != 0) return 9;
    if (stdc_trailing_zeros_us(0x8000) != 15) return 10;
    if (stdc_trailing_zeros_us(0xaaaa) != 1) return 11;
    if (stdc_trailing_zeros_us(0x0018) != 3) return 12;
    if (stdc_trailing_zeros_ui(0x00000000u) != 32) return 13;
    if (stdc_trailing_zeros_ui(0xffffffffu) != 0) return 14;
    if (stdc_trailing_zeros_ui(0x00000001u) != 0) return 15;
    if (stdc_trailing_zeros_ui(0x80000000u) != 31) return 16;
    if (stdc_trailing_zeros_ui(0xaaaaaaaau) != 1) return 17;
    if (stdc_trailing_zeros_ui(0x00000018u) != 3) return 18;
    if (stdc_trailing_zeros_ul(0x0000000000000000ul) != 64) return 19;
    if (stdc_trailing_zeros_ul(0xfffffffffffffffful) != 0) return 20;
    if (stdc_trailing_zeros_ul(0x0000000000000001ul) != 0) return 21;
    if (stdc_trailing_zeros_ul(0x8000000000000000ul) != 63) return 22;
    if (stdc_trailing_zeros_ul(0xaaaaaaaaaaaaaaaaul) != 1) return 23;
    if (stdc_trailing_zeros_ul(0x0000000000000018ul) != 3) return 24;
    if (stdc_trailing_zeros_ull(0x0000000000000000ull) != 64) return 25;
    if (stdc_trailing_zeros_ull(0xffffffffffffffffull) != 0) return 26;
    if (stdc_trailing_zeros_ull(0x0000000000000001ull) != 0) return 27;
    if (stdc_trailing_zeros_ull(0x8000000000000000ull) != 63) return 28;
    if (stdc_trailing_zeros_ull(0xaaaaaaaaaaaaaaaaull) != 1) return 29;
    if (stdc_trailing_zeros_ull(0x0000000000000018ull) != 3) return 30;
    if (stdc_trailing_zeros((unsigned char)0xaa) != 1) return 31; /* generic */
    if (stdc_trailing_zeros((unsigned short)0xaaaa) != 1) return 32; /* generic */
    if (stdc_trailing_zeros((unsigned int)0xaaaaaaaau) != 1) return 33; /* generic */
    if (stdc_trailing_zeros(0xaaaaaaaaaaaaaaaaul) != 1) return 34; /* generic */
    if (stdc_trailing_zeros(0xaaaaaaaaaaaaaaaaull) != 1) return 35; /* generic */
    return 0;
}
