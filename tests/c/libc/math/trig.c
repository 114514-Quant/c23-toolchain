// FEATURES: libc.math.sin libc.math.sinf libc.math.sinl libc.math.cos libc.math.cosf libc.math.cosl libc.math.tan libc.math.tanf libc.math.tanl libc.math.atan libc.math.atanf libc.math.atanl libc.math.asin libc.math.asinf libc.math.acos libc.math.acosf
#include <math.h>
#define M_PI 3.14159265358979323846
// EXIT: 0
int main(void) {
    if (sin(0.0) != 0.0) return 1;
    if (cos(0.0) != 1.0) return 2;
    if (tan(0.0) != 0.0) return 3;
    if (fabs(sin(M_PI)) > 1e-15) return 4;      /* sin(pi) ~ 0 */
    if (fabs(cos(M_PI) + 1.0) > 1e-15) return 5;      /* cos(pi) = -1 */
    if (sin(M_PI/2.0) - 1.0 > 1e-15) return 6;  /* sin(pi/2) = 1 */
    if (cos(M_PI/2.0) > 1e-15) return 7;        /* cos(pi/2) ~ 0 */
    if (tan(M_PI/4.0) - 1.0 > 1e-15) return 8;
    if (sinf(0.0f) != 0.0f) return 9;
    if (cosf(0.0f) != 1.0f) return 10;
    if (tanf(0.0f) != 0.0f) return 11;
    if (sinl(0.0L) != 0.0L) return 12;
    if (cosl(0.0L) != 1.0L) return 13;
    if (tanl(0.0L) != 0.0L) return 14;
    if (asin(0.0) != 0.0) return 15;
    if (asin(1.0) - M_PI/2.0 > 1e-15) return 16;
    if (acos(1.0) != 0.0) return 17;
    if (acos(-1.0) - M_PI > 1e-15) return 18;
    if (asinf(0.0f) != 0.0f) return 19;
    if (acosf(1.0f) != 0.0f) return 20;
    if (atan(0.0) != 0.0) return 21;
    if (atan(1.0) - M_PI/4.0 > 1e-15) return 22;
    if (atanf(0.0f) != 0.0f) return 23;
    if (atanl(0.0L) != 0.0L) return 24;
    /* domain: asin/acos outside [-1,1] -> NaN */
    if (!isnan(asin(2.0))) return 25;
    if (!isnan(acos(-2.0))) return 26;
    if (!isnan(asinf(2.0f))) return 27;
    return 0;
}
