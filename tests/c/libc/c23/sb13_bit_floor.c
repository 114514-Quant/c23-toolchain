// FEATURES: libc.stdbit.stdc_bit_floor libc.stdbit.stdc_bit_floor_uc libc.stdbit.stdc_bit_floor_us libc.stdbit.stdc_bit_floor_ui libc.stdbit.stdc_bit_floor_ul libc.stdbit.stdc_bit_floor_ull
// MODE: run
// EXIT: 0
// stdc_bit_floor: all five widths and the type-generic macro,
// boundary values 0, all-ones, 1, high bit, alternating, 0x18.
#include <stdbit.h>

int main(void) {
    if (stdc_bit_floor_uc(0x00) != 0x00) return 1;
    if (stdc_bit_floor_uc(0xff) != 0x80) return 2;
    if (stdc_bit_floor_uc(0x01) != 0x01) return 3;
    if (stdc_bit_floor_uc(0x80) != 0x80) return 4;
    if (stdc_bit_floor_uc(0xaa) != 0x80) return 5;
    if (stdc_bit_floor_uc(0x18) != 0x10) return 6;
    if (stdc_bit_floor_us(0x0000) != 0x0000) return 7;
    if (stdc_bit_floor_us(0xffff) != 0x8000) return 8;
    if (stdc_bit_floor_us(0x0001) != 0x0001) return 9;
    if (stdc_bit_floor_us(0x8000) != 0x8000) return 10;
    if (stdc_bit_floor_us(0xaaaa) != 0x8000) return 11;
    if (stdc_bit_floor_us(0x0018) != 0x0010) return 12;
    if (stdc_bit_floor_ui(0x00000000u) != 0x00000000u) return 13;
    if (stdc_bit_floor_ui(0xffffffffu) != 0x80000000u) return 14;
    if (stdc_bit_floor_ui(0x00000001u) != 0x00000001u) return 15;
    if (stdc_bit_floor_ui(0x80000000u) != 0x80000000u) return 16;
    if (stdc_bit_floor_ui(0xaaaaaaaau) != 0x80000000u) return 17;
    if (stdc_bit_floor_ui(0x00000018u) != 0x00000010u) return 18;
    if (stdc_bit_floor_ul(0x0000000000000000ul) != 0x0000000000000000ul) return 19;
    if (stdc_bit_floor_ul(0xfffffffffffffffful) != 0x8000000000000000ul) return 20;
    if (stdc_bit_floor_ul(0x0000000000000001ul) != 0x0000000000000001ul) return 21;
    if (stdc_bit_floor_ul(0x8000000000000000ul) != 0x8000000000000000ul) return 22;
    if (stdc_bit_floor_ul(0xaaaaaaaaaaaaaaaaul) != 0x8000000000000000ul) return 23;
    if (stdc_bit_floor_ul(0x0000000000000018ul) != 0x0000000000000010ul) return 24;
    if (stdc_bit_floor_ull(0x0000000000000000ull) != 0x0000000000000000ull) return 25;
    if (stdc_bit_floor_ull(0xffffffffffffffffull) != 0x8000000000000000ull) return 26;
    if (stdc_bit_floor_ull(0x0000000000000001ull) != 0x0000000000000001ull) return 27;
    if (stdc_bit_floor_ull(0x8000000000000000ull) != 0x8000000000000000ull) return 28;
    if (stdc_bit_floor_ull(0xaaaaaaaaaaaaaaaaull) != 0x8000000000000000ull) return 29;
    if (stdc_bit_floor_ull(0x0000000000000018ull) != 0x0000000000000010ull) return 30;
    if (stdc_bit_floor((unsigned char)0xaa) != 0x80) return 31; /* generic */
    if (stdc_bit_floor((unsigned short)0xaaaa) != 0x8000) return 32; /* generic */
    if (stdc_bit_floor((unsigned int)0xaaaaaaaau) != 0x80000000u) return 33; /* generic */
    if (stdc_bit_floor(0xaaaaaaaaaaaaaaaaul) != 0x8000000000000000ul) return 34; /* generic */
    if (stdc_bit_floor(0xaaaaaaaaaaaaaaaaull) != 0x8000000000000000ull) return 35; /* generic */
    return 0;
}
