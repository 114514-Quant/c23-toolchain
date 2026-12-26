/* ORACLE: glibc 2.34 (lrint/llrint, C23 7.12.9.10-12; default RN mode, ties to even) */
// FEATURES: libc.math.lrint libc.math.lrintf libc.math.lrintl libc.math.llrint libc.math.llrintf libc.math.llrintl
#include <math.h>
// EXIT: 0
int main(void) {
    if (lrint(2.5) != 2L) return 1;
    if (lrint(3.5) != 4L) return 2;
    if (lrint(-2.5) != -2L) return 3;
    if (lrint(-3.5) != -4L) return 4;
    if (lrint(0.5) != 0L) return 5;
    if (lrint(1.5) != 2L) return 6;
    if (llrint(2.5) != 2LL) return 7;
    if (llrint(3.5) != 4LL) return 8;
    if (lrintf(2.5f) != 2L) return 9;
    if (lrintl(2.5L) != 2L) return 10;
    if (llrintf(2.5f) != 2LL) return 11;
    if (llrintl(2.5L) != 2.0L) return 12;
    return 0;
}
