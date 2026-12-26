// FEATURES: libc.stdbit.stdc_has_single_bit libc.stdbit.stdc_has_single_bit_uc libc.stdbit.stdc_has_single_bit_us libc.stdbit.stdc_has_single_bit_ui libc.stdbit.stdc_has_single_bit_ul libc.stdbit.stdc_has_single_bit_ull
// MODE: run
// EXIT: 0
// stdc_has_single_bit: all five widths and the type-generic macro,
// boundary values 0, all-ones, 1, high bit, alternating, 0x18.
#include <stdbit.h>

int main(void) {
    if (stdc_has_single_bit_uc(0x00) != 0) return 1;
    if (stdc_has_single_bit_uc(0xff) != 0) return 2;
    if (stdc_has_single_bit_uc(0x01) != 1) return 3;
    if (stdc_has_single_bit_uc(0x80) != 1) return 4;
    if (stdc_has_single_bit_uc(0xaa) != 0) return 5;
    if (stdc_has_single_bit_uc(0x18) != 0) return 6;
    if (stdc_has_single_bit_us(0x0000) != 0) return 7;
    if (stdc_has_single_bit_us(0xffff) != 0) return 8;
    if (stdc_has_single_bit_us(0x0001) != 1) return 9;
    if (stdc_has_single_bit_us(0x8000) != 1) return 10;
    if (stdc_has_single_bit_us(0xaaaa) != 0) return 11;
    if (stdc_has_single_bit_us(0x0018) != 0) return 12;
    if (stdc_has_single_bit_ui(0x00000000u) != 0) return 13;
    if (stdc_has_single_bit_ui(0xffffffffu) != 0) return 14;
    if (stdc_has_single_bit_ui(0x00000001u) != 1) return 15;
    if (stdc_has_single_bit_ui(0x80000000u) != 1) return 16;
    if (stdc_has_single_bit_ui(0xaaaaaaaau) != 0) return 17;
    if (stdc_has_single_bit_ui(0x00000018u) != 0) return 18;
    if (stdc_has_single_bit_ul(0x0000000000000000ul) != 0) return 19;
    if (stdc_has_single_bit_ul(0xfffffffffffffffful) != 0) return 20;
    if (stdc_has_single_bit_ul(0x0000000000000001ul) != 1) return 21;
    if (stdc_has_single_bit_ul(0x8000000000000000ul) != 1) return 22;
    if (stdc_has_single_bit_ul(0xaaaaaaaaaaaaaaaaul) != 0) return 23;
    if (stdc_has_single_bit_ul(0x0000000000000018ul) != 0) return 24;
    if (stdc_has_single_bit_ull(0x0000000000000000ull) != 0) return 25;
    if (stdc_has_single_bit_ull(0xffffffffffffffffull) != 0) return 26;
    if (stdc_has_single_bit_ull(0x0000000000000001ull) != 1) return 27;
    if (stdc_has_single_bit_ull(0x8000000000000000ull) != 1) return 28;
    if (stdc_has_single_bit_ull(0xaaaaaaaaaaaaaaaaull) != 0) return 29;
    if (stdc_has_single_bit_ull(0x0000000000000018ull) != 0) return 30;
    if (stdc_has_single_bit((unsigned char)0xaa) != 0) return 31; /* generic */
    if (stdc_has_single_bit((unsigned short)0xaaaa) != 0) return 32; /* generic */
    if (stdc_has_single_bit((unsigned int)0xaaaaaaaau) != 0) return 33; /* generic */
    if (stdc_has_single_bit(0xaaaaaaaaaaaaaaaaul) != 0) return 34; /* generic */
    if (stdc_has_single_bit(0xaaaaaaaaaaaaaaaaull) != 0) return 35; /* generic */
    return 0;
}
