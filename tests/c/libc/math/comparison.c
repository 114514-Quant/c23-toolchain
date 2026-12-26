/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.isgreater libc.math.isgreaterequal libc.math.isless libc.math.islessequal libc.math.islessgreater libc.math.isunordered libc.math.iseqsig
#include <math.h>
// EXIT: 0
int main(void) {
    double nan = NAN;
    /* ordinary comparisons */
    if (isgreater(2.0, 1.0) == 0) return 1;
    if (isgreater(1.0, 2.0)) return 2;
    if (isgreater(1.0, 1.0)) return 3;
    if (isgreaterequal(1.0, 1.0) == 0) return 4;
    if (isgreaterequal(1.0, 2.0)) return 5;
    if (isless(1.0, 2.0) == 0) return 6;
    if (isless(2.0, 1.0)) return 7;
    if (isless(1.0, 1.0)) return 8;
    if (islessequal(1.0, 1.0) == 0) return 9;
    if (islessequal(2.0, 1.0)) return 10;
    if (islessgreater(1.0, 2.0) == 0) return 11;
    if (islessgreater(2.0, 1.0) == 0) return 12;
    if (islessgreater(1.0, 1.0)) return 13;

    /* NaN: all false except isunordered */
    if (isgreater(nan, 1.0)) return 14;
    if (isgreaterequal(nan, 1.0)) return 15;
    if (isless(nan, 1.0)) return 16;
    if (islessequal(nan, 1.0)) return 17;
    if (islessgreater(nan, 1.0)) return 18;
    if (isunordered(nan, 1.0) == 0) return 19;
    if (isunordered(1.0, nan) == 0) return 20;
    if (isunordered(1.0, 2.0)) return 21;

    /* iseqsig: raises invalid on unequal NaNs, quiet equality otherwise */
    if (iseqsig(1.0, 1.0) == 0) return 22;
    if (iseqsig(1.0, 2.0)) return 23;
    if (iseqsig(0.0, -0.0) == 0) return 24;
    return 0;
}
