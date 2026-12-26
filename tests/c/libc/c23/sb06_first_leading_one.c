// FEATURES: libc.stdbit.stdc_first_leading_one libc.stdbit.stdc_first_leading_one_uc libc.stdbit.stdc_first_leading_one_us libc.stdbit.stdc_first_leading_one_ui libc.stdbit.stdc_first_leading_one_ul libc.stdbit.stdc_first_leading_one_ull
// MODE: run
// EXIT: 0
// stdc_first_leading_one: all five widths and the type-generic macro,
// Indices count from the most significant bit (C23 7.18.6/7.18.7).
// boundary values 0, all-ones, 1, high bit, alternating, 0x18.
#include <stdbit.h>

int main(void) {
    if (stdc_first_leading_one_uc(0x00) != 0) return 1;
    if (stdc_first_leading_one_uc(0xff) != 1) return 2;
    if (stdc_first_leading_one_uc(0x01) != 8) return 3;
    if (stdc_first_leading_one_uc(0x80) != 1) return 4;
    if (stdc_first_leading_one_uc(0xaa) != 1) return 5;
    if (stdc_first_leading_one_uc(0x18) != 4) return 6;
    if (stdc_first_leading_one_us(0x0000) != 0) return 7;
    if (stdc_first_leading_one_us(0xffff) != 1) return 8;
    if (stdc_first_leading_one_us(0x0001) != 16) return 9;
    if (stdc_first_leading_one_us(0x8000) != 1) return 10;
    if (stdc_first_leading_one_us(0xaaaa) != 1) return 11;
    if (stdc_first_leading_one_us(0x0018) != 12) return 12;
    if (stdc_first_leading_one_ui(0x00000000u) != 0) return 13;
    if (stdc_first_leading_one_ui(0xffffffffu) != 1) return 14;
    if (stdc_first_leading_one_ui(0x00000001u) != 32) return 15;
    if (stdc_first_leading_one_ui(0x80000000u) != 1) return 16;
    if (stdc_first_leading_one_ui(0xaaaaaaaau) != 1) return 17;
    if (stdc_first_leading_one_ui(0x00000018u) != 28) return 18;
    if (stdc_first_leading_one_ul(0x0000000000000000ul) != 0) return 19;
    if (stdc_first_leading_one_ul(0xfffffffffffffffful) != 1) return 20;
    if (stdc_first_leading_one_ul(0x0000000000000001ul) != 64) return 21;
    if (stdc_first_leading_one_ul(0x8000000000000000ul) != 1) return 22;
    if (stdc_first_leading_one_ul(0xaaaaaaaaaaaaaaaaul) != 1) return 23;
    if (stdc_first_leading_one_ul(0x0000000000000018ul) != 60) return 24;
    if (stdc_first_leading_one_ull(0x0000000000000000ull) != 0) return 25;
    if (stdc_first_leading_one_ull(0xffffffffffffffffull) != 1) return 26;
    if (stdc_first_leading_one_ull(0x0000000000000001ull) != 64) return 27;
    if (stdc_first_leading_one_ull(0x8000000000000000ull) != 1) return 28;
    if (stdc_first_leading_one_ull(0xaaaaaaaaaaaaaaaaull) != 1) return 29;
    if (stdc_first_leading_one_ull(0x0000000000000018ull) != 60) return 30;
    if (stdc_first_leading_one((unsigned char)0xaa) != 1) return 31; /* generic */
    if (stdc_first_leading_one((unsigned short)0xaaaa) != 1) return 32; /* generic */
    if (stdc_first_leading_one((unsigned int)0xaaaaaaaau) != 1) return 33; /* generic */
    if (stdc_first_leading_one(0xaaaaaaaaaaaaaaaaul) != 1) return 34; /* generic */
    if (stdc_first_leading_one(0xaaaaaaaaaaaaaaaaull) != 1) return 35; /* generic */
    return 0;
}
