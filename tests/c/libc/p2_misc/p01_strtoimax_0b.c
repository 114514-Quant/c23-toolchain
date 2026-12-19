// FEATURES: libc.inttypes.strtoimax libc.inttypes.strtoumax
// MODE: run
// EXIT: 0
// ORACLE: none
// C23: base 0 / 2 accept a 0b/0B prefix; base 8 and base 16 keep their old
// forms, and a lone "0" is still parsed when no valid binary digit follows.
#include <inttypes.h>

int main(void) {
    char s1[] = "0b1101";
    char s2[] = "0B1101";
    char s3[] = "-0b1101";
    char s4[] = "0b";
    char s5[] = "0b2";
    char s6[] = "0b0";
    char s7[] = "0b1101";
    char s8[] = "0b1101";
    char *e;

    if (strtoimax(s1, &e, 0) != 13 || e != s1 + 6) return 1;
    if (strtoimax(s2, &e, 0) != 13 || e != s2 + 6) return 2;
    if (strtoimax(s1, &e, 2) != 13 || e != s1 + 6) return 3;
    if (strtoimax(s3, &e, 0) != -13 || e != s3 + 7) return 4;
    if (strtoimax(s4, &e, 0) != 0 || e != s4 + 1) return 5;
    if (strtoimax(s5, &e, 0) != 0 || e != s5 + 1) return 6;
    if (strtoimax(s6, &e, 0) != 0 || e != s6 + 3) return 7;
    if (strtoimax(s7, &e, 16) != 0xb1101 || e != s7 + 6) return 8;
    if (strtoimax(s8, &e, 8) != 0 || e != s8 + 1) return 9;
    if (strtoumax("0b1000000000000000000000000000000000000000000000000000000000000000",
                  (char **)0, 2) != 9223372036854775808ULL) return 10;
    if (strtoumax("-0b1", (char **)0, 0) != (uintmax_t)-1) return 11;
    return 0;
}
