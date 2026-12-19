// FEATURES: libc.inttypes.SCNd8 libc.inttypes.SCNd64 libc.inttypes.SCNdMAX libc.inttypes.SCNdPTR libc.inttypes.SCNdLEAST8 libc.inttypes.SCNdFAST32 libc.inttypes.SCNuMAX libc.inttypes.SCNx64 libc.inttypes.SCNb32
// MODE: run
// EXIT: 0
// The SCN* macros carry the scanf length modifier of each type.
#include <inttypes.h>

static int eq(const char *s, const char *t) {
    while (*s && *s == *t) { s++; t++; }
    return *s == *t;
}

int main(void) {
    int rc = 0;
    if (!eq(SCNd8, "hhd")) return 1;
    if (!eq(SCNd16, "hd")) return 2;
    if (!eq(SCNd32, "d")) return 3;
    if (!eq(SCNd64, "ld")) return 4;
    if (!eq(SCNdLEAST8, "hhd")) return 5;
    if (!eq(SCNdLEAST16, "hd")) return 6;
    if (!eq(SCNdLEAST32, "d")) return 7;
    if (!eq(SCNdLEAST64, "ld")) return 8;
    if (!eq(SCNdFAST8, "hhd")) return 9;
    if (!eq(SCNdFAST16, "ld")) return 10;
    if (!eq(SCNdFAST32, "ld")) return 11;
    if (!eq(SCNdFAST64, "ld")) return 12;
    if (!eq(SCNdMAX, "ld")) return 13;
    if (!eq(SCNdPTR, "ld")) return 14;
    if (!eq(SCNi8, "hhi")) return 15;
    if (!eq(SCNi16, "hi")) return 16;
    if (!eq(SCNi32, "i")) return 17;
    if (!eq(SCNi64, "li")) return 18;
    if (!eq(SCNiLEAST8, "hhi")) return 19;
    if (!eq(SCNiLEAST16, "hi")) return 20;
    if (!eq(SCNiLEAST32, "i")) return 21;
    if (!eq(SCNiLEAST64, "li")) return 22;
    if (!eq(SCNiFAST8, "hhi")) return 23;
    if (!eq(SCNiFAST16, "li")) return 24;
    if (!eq(SCNiFAST32, "li")) return 25;
    if (!eq(SCNiFAST64, "li")) return 26;
    if (!eq(SCNiMAX, "li")) return 27;
    if (!eq(SCNiPTR, "li")) return 28;
    if (!eq(SCNb8, "hhb")) return 29;
    if (!eq(SCNb16, "hb")) return 30;
    if (!eq(SCNb32, "b")) return 31;
    if (!eq(SCNb64, "lb")) return 32;
    if (!eq(SCNbLEAST8, "hhb")) return 33;
    if (!eq(SCNbLEAST16, "hb")) return 34;
    if (!eq(SCNbLEAST32, "b")) return 35;
    if (!eq(SCNbLEAST64, "lb")) return 36;
    if (!eq(SCNbFAST8, "hhb")) return 37;
    if (!eq(SCNbFAST16, "lb")) return 38;
    if (!eq(SCNbFAST32, "lb")) return 39;
    if (!eq(SCNbFAST64, "lb")) return 40;
    if (!eq(SCNbMAX, "lb")) return 41;
    if (!eq(SCNbPTR, "lb")) return 42;
    if (!eq(SCNo8, "hho")) return 43;
    if (!eq(SCNo16, "ho")) return 44;
    if (!eq(SCNo32, "o")) return 45;
    if (!eq(SCNo64, "lo")) return 46;
    if (!eq(SCNoLEAST8, "hho")) return 47;
    if (!eq(SCNoLEAST16, "ho")) return 48;
    if (!eq(SCNoLEAST32, "o")) return 49;
    if (!eq(SCNoLEAST64, "lo")) return 50;
    if (!eq(SCNoFAST8, "hho")) return 51;
    if (!eq(SCNoFAST16, "lo")) return 52;
    if (!eq(SCNoFAST32, "lo")) return 53;
    if (!eq(SCNoFAST64, "lo")) return 54;
    if (!eq(SCNoMAX, "lo")) return 55;
    if (!eq(SCNoPTR, "lo")) return 56;
    if (!eq(SCNu8, "hhu")) return 57;
    if (!eq(SCNu16, "hu")) return 58;
    if (!eq(SCNu32, "u")) return 59;
    if (!eq(SCNu64, "lu")) return 60;
    if (!eq(SCNuLEAST8, "hhu")) return 61;
    if (!eq(SCNuLEAST16, "hu")) return 62;
    if (!eq(SCNuLEAST32, "u")) return 63;
    if (!eq(SCNuLEAST64, "lu")) return 64;
    if (!eq(SCNuFAST8, "hhu")) return 65;
    if (!eq(SCNuFAST16, "lu")) return 66;
    if (!eq(SCNuFAST32, "lu")) return 67;
    if (!eq(SCNuFAST64, "lu")) return 68;
    if (!eq(SCNuMAX, "lu")) return 69;
    if (!eq(SCNuPTR, "lu")) return 70;
    if (!eq(SCNx8, "hhx")) return 71;
    if (!eq(SCNx16, "hx")) return 72;
    if (!eq(SCNx32, "x")) return 73;
    if (!eq(SCNx64, "lx")) return 74;
    if (!eq(SCNxLEAST8, "hhx")) return 75;
    if (!eq(SCNxLEAST16, "hx")) return 76;
    if (!eq(SCNxLEAST32, "x")) return 77;
    if (!eq(SCNxLEAST64, "lx")) return 78;
    if (!eq(SCNxFAST8, "hhx")) return 79;
    if (!eq(SCNxFAST16, "lx")) return 80;
    if (!eq(SCNxFAST32, "lx")) return 81;
    if (!eq(SCNxFAST64, "lx")) return 82;
    if (!eq(SCNxMAX, "lx")) return 83;
    if (!eq(SCNxPTR, "lx")) return 84;
    return 0;
}
