// FEATURES: libc.stdbit.stdc_bit_floor_uc libc.stdbit.stdc_bit_floor_us libc.stdbit.stdc_bit_floor_ui
// MODE: run
// EXIT: 0
// ORACLE: none
// stdc_bit_floor: widths 8/16/32; expected values from C23 (N3220) §7.18 semantics;
// glibc 2.39 has no <stdbit.h>, so no gcc oracle is available for this header.
#include <stdio.h>
#include <stdbit.h>

int main(void) {
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x0));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x1));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x2));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x3));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x18));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0xf));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0xf0));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0xfe));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x80));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0x55));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0xaa));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_uc(0xff));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x0));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x1));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x2));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x3));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x18));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0xf));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0xf0));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0xfffe));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x8000));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0x5555));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0xaaaa));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_us(0xffff));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x0u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x1u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x2u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x3u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x18u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0xfu));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0xf0u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0xfffffffeu));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x80000000u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0x55555555u));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0xaaaaaaaau));
    printf("%llu\n", (unsigned long long)stdc_bit_floor_ui(0xffffffffu));
    return 0;
}
