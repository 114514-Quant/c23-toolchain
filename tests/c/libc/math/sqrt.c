// FEATURES: libc.math.sqrt libc.math.sqrtf libc.math.sqrtl
#include <math.h>
// EXIT: 0
int main(void) {
    if (sqrt(4.0) != 2.0) return 1;
    if (sqrt(0.0) != 0.0) return 2;
    if (sqrt(2.25) != 1.5) return 3;
    if (sqrt(0.25) != 0.5) return 4;
    if (sqrtf(16.0f) != 4.0f) return 5;
    if (sqrtf(2.25f) != 1.5f) return 6;
    if (sqrtl(9.0L) != 3.0L) return 7;
    if (sqrtl(0.25L) != 0.5L) return 8;
    /* negative -> NaN (domain error), no -0.0 */
    if (!isnan(sqrt(-1.0))) return 9;
    if (!isnan(sqrtf(-1.0f))) return 10;
    if (!isnan(sqrtl(-1.0L))) return 11;
    if (isinf(sqrt(INFINITY)) == 0) return 12;
    if (signbit(sqrt(-0.0)) == 0) return 13;   /* sqrt(-0) = -0 */
    return 0;
}
