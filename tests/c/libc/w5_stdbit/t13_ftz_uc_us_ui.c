// FEATURES: libc.stdbit.stdc_first_trailing_zero_uc libc.stdbit.stdc_first_trailing_zero_us libc.stdbit.stdc_first_trailing_zero_ui
// MODE: run
// EXIT: 0
// ORACLE: none
// stdc_first_trailing_zero: widths 8/16/32; expected values from C23 (N3220) §7.18 semantics;
// glibc 2.39 has no <stdbit.h>, so no gcc oracle is available for this header.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x0));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x1));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x2));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x3));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x18));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0xf));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0xf0));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0xfe));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x80));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0x55));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0xaa));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_uc(0xff));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x0));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x1));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x2));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x3));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x18));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0xf));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0xf0));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0xfffe));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x8000));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0x5555));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0xaaaa));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_us(0xffff));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x0u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x1u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x2u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x3u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x18u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0xfu));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0xf0u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0xfffffffeu));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x80000000u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0x55555555u));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0xaaaaaaaau));
    printf("%u\n", (unsigned)stdc_first_trailing_zero_ui(0xffffffffu));
    return 0;
}
