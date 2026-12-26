/* ORACLE: none (glibc 2.34 lacks compoundn) */
// FEATURES: libc.math.compoundn libc.math.compoundnf libc.math.compoundnl
#include <math.h>
// EXIT: 0
int main(void) {
    /* compoundn(x, n) = (1+x)^n */
    if (compoundn(0.0, 5) != 1.0) return 1;
    if (compoundn(0.5, 2) != 2.25) return 2;
    if (compoundn(0.5, 1) != 1.5) return 3;
    if (compoundn(0.25, 2) != 1.5625) return 4;
    if (compoundn(-0.5, 2) != 0.25) return 5;
    if (compoundn(-0.5, 3) != 0.125) return 6;
    if (compoundn(1.0, 10) != 1024.0) return 7;
    if (compoundn(0.1, 0) != 1.0) return 8;
    if (compoundn(-1.0, 0) != 1.0) return 9;
    if (compoundn(-1.0, 5) != 0.0) return 10;
    if (compoundnf(0.5f, 2) != 2.25f) return 11;
    if (compoundnf(0.0f, 3) != 1.0f) return 12;
    if (compoundnl(0.5L, 2) != 2.25L) return 13;
    if (compoundnl(0.25L, 3) != 1.953125L) return 14;
    return 0;
}
