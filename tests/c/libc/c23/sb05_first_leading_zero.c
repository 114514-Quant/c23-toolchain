// FEATURES: libc.stdbit.stdc_first_leading_zero libc.stdbit.stdc_first_leading_zero_uc libc.stdbit.stdc_first_leading_zero_us libc.stdbit.stdc_first_leading_zero_ui libc.stdbit.stdc_first_leading_zero_ul libc.stdbit.stdc_first_leading_zero_ull
// MODE: run
// EXIT: 0
// stdc_first_leading_zero: all five widths and the type-generic macro,
// Indices count from the most significant bit (C23 7.18.6/7.18.7).
// boundary values 0, all-ones, 1, high bit, alternating, 0x18.
#include <stdbit.h>

int main(void) {
    if (stdc_first_leading_zero_uc(0x00) != 1) return 1;
    if (stdc_first_leading_zero_uc(0xff) != 0) return 2;
    if (stdc_first_leading_zero_uc(0x01) != 1) return 3;
    if (stdc_first_leading_zero_uc(0x80) != 2) return 4;
    if (stdc_first_leading_zero_uc(0xaa) != 2) return 5;
    if (stdc_first_leading_zero_uc(0x18) != 1) return 6;
    if (stdc_first_leading_zero_us(0x0000) != 1) return 7;
    if (stdc_first_leading_zero_us(0xffff) != 0) return 8;
    if (stdc_first_leading_zero_us(0x0001) != 1) return 9;
    if (stdc_first_leading_zero_us(0x8000) != 2) return 10;
    if (stdc_first_leading_zero_us(0xaaaa) != 2) return 11;
    if (stdc_first_leading_zero_us(0x0018) != 1) return 12;
    if (stdc_first_leading_zero_ui(0x00000000u) != 1) return 13;
    if (stdc_first_leading_zero_ui(0xffffffffu) != 0) return 14;
    if (stdc_first_leading_zero_ui(0x00000001u) != 1) return 15;
    if (stdc_first_leading_zero_ui(0x80000000u) != 2) return 16;
    if (stdc_first_leading_zero_ui(0xaaaaaaaau) != 2) return 17;
    if (stdc_first_leading_zero_ui(0x00000018u) != 1) return 18;
    if (stdc_first_leading_zero_ul(0x0000000000000000ul) != 1) return 19;
    if (stdc_first_leading_zero_ul(0xfffffffffffffffful) != 0) return 20;
    if (stdc_first_leading_zero_ul(0x0000000000000001ul) != 1) return 21;
    if (stdc_first_leading_zero_ul(0x8000000000000000ul) != 2) return 22;
    if (stdc_first_leading_zero_ul(0xaaaaaaaaaaaaaaaaul) != 2) return 23;
    if (stdc_first_leading_zero_ul(0x0000000000000018ul) != 1) return 24;
    if (stdc_first_leading_zero_ull(0x0000000000000000ull) != 1) return 25;
    if (stdc_first_leading_zero_ull(0xffffffffffffffffull) != 0) return 26;
    if (stdc_first_leading_zero_ull(0x0000000000000001ull) != 1) return 27;
    if (stdc_first_leading_zero_ull(0x8000000000000000ull) != 2) return 28;
    if (stdc_first_leading_zero_ull(0xaaaaaaaaaaaaaaaaull) != 2) return 29;
    if (stdc_first_leading_zero_ull(0x0000000000000018ull) != 1) return 30;
    if (stdc_first_leading_zero((unsigned char)0xaa) != 2) return 31; /* generic */
    if (stdc_first_leading_zero((unsigned short)0xaaaa) != 2) return 32; /* generic */
    if (stdc_first_leading_zero((unsigned int)0xaaaaaaaau) != 2) return 33; /* generic */
    if (stdc_first_leading_zero(0xaaaaaaaaaaaaaaaaul) != 2) return 34; /* generic */
    if (stdc_first_leading_zero(0xaaaaaaaaaaaaaaaaull) != 2) return 35; /* generic */
    return 0;
}
