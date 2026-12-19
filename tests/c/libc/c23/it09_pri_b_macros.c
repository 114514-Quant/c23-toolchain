// FEATURES: libc.inttypes.PRIb32 libc.inttypes.PRIB32
// MODE: run
// EXIT: 0
// C23 adds the binary conversion specifiers b and B to the PRI* family.
#include <inttypes.h>

static int eq(const char *s, const char *t) {
    while (*s && *s == *t) { s++; t++; }
    return *s == *t;
}

int main(void) {
    int rc = 0;
    if (!eq(PRIb8, "b")) return 1;
    if (!eq(PRIb16, "b")) return 2;
    if (!eq(PRIb32, "b")) return 3;
    if (!eq(PRIb64, "lb")) return 4;
    if (!eq(PRIbLEAST8, "b")) return 5;
    if (!eq(PRIbLEAST16, "b")) return 6;
    if (!eq(PRIbLEAST32, "b")) return 7;
    if (!eq(PRIbLEAST64, "lb")) return 8;
    if (!eq(PRIbFAST8, "b")) return 9;
    if (!eq(PRIbFAST16, "lb")) return 10;
    if (!eq(PRIbFAST32, "lb")) return 11;
    if (!eq(PRIbFAST64, "lb")) return 12;
    if (!eq(PRIbMAX, "lb")) return 13;
    if (!eq(PRIbPTR, "lb")) return 14;
    if (!eq(PRIB8, "B")) return 15;
    if (!eq(PRIB16, "B")) return 16;
    if (!eq(PRIB32, "B")) return 17;
    if (!eq(PRIB64, "lB")) return 18;
    if (!eq(PRIBLEAST8, "B")) return 19;
    if (!eq(PRIBLEAST16, "B")) return 20;
    if (!eq(PRIBLEAST32, "B")) return 21;
    if (!eq(PRIBLEAST64, "lB")) return 22;
    if (!eq(PRIBFAST8, "B")) return 23;
    if (!eq(PRIBFAST16, "lB")) return 24;
    if (!eq(PRIBFAST32, "lB")) return 25;
    if (!eq(PRIBFAST64, "lB")) return 26;
    if (!eq(PRIBMAX, "lB")) return 27;
    if (!eq(PRIBPTR, "lB")) return 28;
    return 0;
}
