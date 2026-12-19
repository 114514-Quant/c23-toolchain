// FEATURES: libc.math.pow libc.math.powf libc.math.powl
#include <math.h>
// EXIT: 0
int main(void) {
    if (pow(2.0, 10.0) != 1024.0) return 1;
    if (pow(2.0, 0.0) != 1.0) return 2;
    if (pow(2.0, -1.0) != 0.5) return 3;
    if (pow(0.5, 2.0) != 0.25) return 4;
    if (pow(-2.0, 3.0) != -8.0) return 5;   /* odd integer exponent */
    if (pow(-2.0, 2.0) != 4.0) return 6;
    if (pow(10.0, 2.0) != 100.0) return 7;
    if (powf(2.0f, 3.0f) != 8.0f) return 8;
    if (powf(3.0f, 2.0f) != 9.0f) return 9;
    if (powl(2.0L, 4.0L) != 16.0L) return 10;
    /* special cases from C23 */
    if (pow(1.0, 1e300) != 1.0) return 11;
    if (pow(1.0, NAN) != 1.0) return 12;
    if (pow(NAN, 0.0) != 1.0) return 13;
    if (!isinf(pow(2.0, 1e4))) return 14;
    if (pow(2.0, -1e4) != 0.0) return 15;
    if (!isnan(pow(-1.0, 0.5))) return 16;  /* invalid */
    return 0;
}
