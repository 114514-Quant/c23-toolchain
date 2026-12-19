/* ORACLE: glibc 2.34 (scalbn/scalbln, C23 7.12.11.4-6) */
// FEATURES: libc.math.scalbn libc.math.scalbnf libc.math.scalbnl libc.math.scalbln libc.math.scalblnf libc.math.scalblnl
#include <math.h>
// EXIT: 0
int main(void) {
    if (scalbn(1.0, 10) != 1024.0) return 1;
    if (scalbn(3.0, 2) != 12.0) return 2;
    if (scalbn(0.75, 4) != 12.0) return 3;
    if (scalbn(1.0, -1074) != 0x1p-1074) return 4;
    if (scalbn(0x1p-1074, 1074) != 1.0) return 5;
    if (scalbn(0.0, 100) != 0.0) return 6;
    if (scalbnf(1.0f, 10) != 1024.0f) return 7;
    if (scalbnl(1.0L, 10) != 1024.0L) return 8;
    if (scalbln(1.0, 100L) != 0x1p100) return 9;
    if (scalbln(1.0, -100L) != 0x1p-100) return 10;
    return 0;
}
