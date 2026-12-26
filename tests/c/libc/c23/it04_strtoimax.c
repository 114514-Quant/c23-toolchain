// FEATURES: libc.inttypes.strtoimax
// MODE: run
// EXIT: 0
#include <inttypes.h>

int main(void) {
    char *end = 0;
    if (strtoimax("42", 0, 10) != 42) return 1;
    if (strtoimax("  -42xyz", &end, 10) != -42) return 2;
    if (end == 0 || *end != 'x') return 3;
    if (strtoimax("ff", &end, 16) != 255) return 4;
    if (strtoimax("0x10", &end, 0) != 16) return 5;
    if (strtoimax("010", &end, 0) != 8) return 6;
    if (strtoimax("777", &end, 8) != 511) return 7;
    if (strtoimax("+7", &end, 10) != 7) return 8;
    if (strtoimax("z", &end, 10) != 0) return 9;
    if (end == 0 || *end != 'z') return 10;
    if (strtoimax("9223372036854775807", 0, 10) != (intmax_t)9223372036854775807) return 11;
    return 0;
}
