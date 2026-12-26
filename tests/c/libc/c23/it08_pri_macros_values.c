// FEATURES: libc.inttypes.PRId8 libc.inttypes.PRId64 libc.inttypes.PRIdMAX libc.inttypes.PRIdPTR libc.inttypes.PRIdLEAST8 libc.inttypes.PRIdFAST32 libc.inttypes.PRIuMAX libc.inttypes.PRIx64 libc.inttypes.PRIX64
// MODE: run
// EXIT: 0
// The PRI* macros expand to the length modifiers of the x86_64 LP64
// <stdint.h> layout (docs/DESIGN.md §2, glibc-compatible).
#include <inttypes.h>

static int eq(const char *s, const char *t) {
    while (*s && *s == *t) { s++; t++; }
    return *s == *t;
}

int main(void) {
    int rc = 0;
    if (!eq(PRId8, "d")) return 1;
    if (!eq(PRId16, "d")) return 2;
    if (!eq(PRId32, "d")) return 3;
    if (!eq(PRId64, "ld")) return 4;
    if (!eq(PRIdLEAST8, "d")) return 5;
    if (!eq(PRIdLEAST16, "d")) return 6;
    if (!eq(PRIdLEAST32, "d")) return 7;
    if (!eq(PRIdLEAST64, "ld")) return 8;
    if (!eq(PRIdFAST8, "d")) return 9;
    if (!eq(PRIdFAST16, "ld")) return 10;
    if (!eq(PRIdFAST32, "ld")) return 11;
    if (!eq(PRIdFAST64, "ld")) return 12;
    if (!eq(PRIdMAX, "ld")) return 13;
    if (!eq(PRIdPTR, "ld")) return 14;
    if (!eq(PRIi8, "i")) return 15;
    if (!eq(PRIi16, "i")) return 16;
    if (!eq(PRIi32, "i")) return 17;
    if (!eq(PRIi64, "li")) return 18;
    if (!eq(PRIiLEAST8, "i")) return 19;
    if (!eq(PRIiLEAST16, "i")) return 20;
    if (!eq(PRIiLEAST32, "i")) return 21;
    if (!eq(PRIiLEAST64, "li")) return 22;
    if (!eq(PRIiFAST8, "i")) return 23;
    if (!eq(PRIiFAST16, "li")) return 24;
    if (!eq(PRIiFAST32, "li")) return 25;
    if (!eq(PRIiFAST64, "li")) return 26;
    if (!eq(PRIiMAX, "li")) return 27;
    if (!eq(PRIiPTR, "li")) return 28;
    if (!eq(PRIo8, "o")) return 29;
    if (!eq(PRIo16, "o")) return 30;
    if (!eq(PRIo32, "o")) return 31;
    if (!eq(PRIo64, "lo")) return 32;
    if (!eq(PRIoLEAST8, "o")) return 33;
    if (!eq(PRIoLEAST16, "o")) return 34;
    if (!eq(PRIoLEAST32, "o")) return 35;
    if (!eq(PRIoLEAST64, "lo")) return 36;
    if (!eq(PRIoFAST8, "o")) return 37;
    if (!eq(PRIoFAST16, "lo")) return 38;
    if (!eq(PRIoFAST32, "lo")) return 39;
    if (!eq(PRIoFAST64, "lo")) return 40;
    if (!eq(PRIoMAX, "lo")) return 41;
    if (!eq(PRIoPTR, "lo")) return 42;
    if (!eq(PRIu8, "u")) return 43;
    if (!eq(PRIu16, "u")) return 44;
    if (!eq(PRIu32, "u")) return 45;
    if (!eq(PRIu64, "lu")) return 46;
    if (!eq(PRIuLEAST8, "u")) return 47;
    if (!eq(PRIuLEAST16, "u")) return 48;
    if (!eq(PRIuLEAST32, "u")) return 49;
    if (!eq(PRIuLEAST64, "lu")) return 50;
    if (!eq(PRIuFAST8, "u")) return 51;
    if (!eq(PRIuFAST16, "lu")) return 52;
    if (!eq(PRIuFAST32, "lu")) return 53;
    if (!eq(PRIuFAST64, "lu")) return 54;
    if (!eq(PRIuMAX, "lu")) return 55;
    if (!eq(PRIuPTR, "lu")) return 56;
    if (!eq(PRIx8, "x")) return 57;
    if (!eq(PRIx16, "x")) return 58;
    if (!eq(PRIx32, "x")) return 59;
    if (!eq(PRIx64, "lx")) return 60;
    if (!eq(PRIxLEAST8, "x")) return 61;
    if (!eq(PRIxLEAST16, "x")) return 62;
    if (!eq(PRIxLEAST32, "x")) return 63;
    if (!eq(PRIxLEAST64, "lx")) return 64;
    if (!eq(PRIxFAST8, "x")) return 65;
    if (!eq(PRIxFAST16, "lx")) return 66;
    if (!eq(PRIxFAST32, "lx")) return 67;
    if (!eq(PRIxFAST64, "lx")) return 68;
    if (!eq(PRIxMAX, "lx")) return 69;
    if (!eq(PRIxPTR, "lx")) return 70;
    if (!eq(PRIX8, "X")) return 71;
    if (!eq(PRIX16, "X")) return 72;
    if (!eq(PRIX32, "X")) return 73;
    if (!eq(PRIX64, "lX")) return 74;
    if (!eq(PRIXLEAST8, "X")) return 75;
    if (!eq(PRIXLEAST16, "X")) return 76;
    if (!eq(PRIXLEAST32, "X")) return 77;
    if (!eq(PRIXLEAST64, "lX")) return 78;
    if (!eq(PRIXFAST8, "X")) return 79;
    if (!eq(PRIXFAST16, "lX")) return 80;
    if (!eq(PRIXFAST32, "lX")) return 81;
    if (!eq(PRIXFAST64, "lX")) return 82;
    if (!eq(PRIXMAX, "lX")) return 83;
    if (!eq(PRIXPTR, "lX")) return 84;
    return 0;
}
