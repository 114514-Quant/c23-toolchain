// FEATURES: libc.inttypes.SCNd16 libc.inttypes.SCNu32 libc.inttypes.SCNx64 libc.inttypes.SCNu8 libc.inttypes.SCNdMAX libc.inttypes.SCNb32 libc.stdio.sscanf
// MODE: run
// EXIT: 0
// The SCN* macros compose with "%" into format strings for the scanf family.
#include <inttypes.h>
#include <stdio.h>

int main(void) {
    int16_t a;
    if (sscanf("-300", "%" SCNd16, &a) != 1 || a != -300) return 1;

    uint32_t b;
    if (sscanf("4000000000", "%" SCNu32, &b) != 1 || b != 4000000000u) return 2;

    uint64_t c;
    if (sscanf("ff", "%" SCNx64, &c) != 1 || c != 255) return 3;

    uint8_t d;
    if (sscanf("200", "%" SCNu8, &d) != 1 || d != 200) return 4;

    intmax_t e;
    if (sscanf("-5", "%" SCNdMAX, &e) != 1 || e != -5) return 5;

    uint32_t f;
    if (sscanf("101", "%" SCNb32, &f) != 1 || f != 5) return 6;

    int8_t g;
    if (sscanf("-100", "%" SCNd8, &g) != 1 || g != -100) return 7;

    uint16_t h;
    if (sscanf("ffff", "%" SCNx16, &h) != 1 || h != 0xffffu) return 8;
    return 0;
}
