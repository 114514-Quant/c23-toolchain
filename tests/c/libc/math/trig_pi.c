/* ORACLE: none (glibc 2.34 lacks the *pi trigonometric family) */
// FEATURES: libc.math.sinpi libc.math.sinpif libc.math.sinpil libc.math.cospi libc.math.cospif libc.math.cospil libc.math.tanpi libc.math.tanpif libc.math.tanpil libc.math.asinpi libc.math.asinpif libc.math.asinpil libc.math.acospi libc.math.acospif libc.math.acospil libc.math.atanpi libc.math.atanpif libc.math.atanpil libc.math.atan2pi libc.math.atan2pif libc.math.atan2pil
#include <math.h>
// EXIT: 0
int main(void) {
    /* sinpi(x) = sin(pi*x), exact zeros at integers */
    if (sinpi(0.0) != 0.0) return 1;
    if (sinpi(0.5) != 1.0) return 2;
    if (sinpi(1.0) != 0.0) return 3;
    if (sinpi(1.5) != -1.0) return 4;
    if (sinpi(2.0) != 0.0) return 5;
    if (sinpi(-0.5) != -1.0) return 6;
    if (sinpif(0.5f) != 1.0f) return 7;
    if (sinpil(0.5L) != 1.0L) return 8;

    /* cospi(x) = cos(pi*x): +1 at even integers, -1 at odd, 0 at half-integers */
    if (cospi(0.0) != 1.0) return 9;
    if (cospi(1.0) != -1.0) return 10;
    if (cospi(2.0) != 1.0) return 11;
    if (cospi(0.5) != 0.0) return 12;
    if (cospi(1.5) != 0.0) return 13;
    if (cospif(0.0f) != 1.0f) return 14;
    if (cospil(1.0L) != -1.0L) return 15;

    /* tanpi(x): 0 at integers, pole at half-integers (tanpi(n+1/2) = +inf for even n, F.10.1), 1 at quarter-integers */
    if (tanpi(0.0) != 0.0) return 16;
    if (tanpi(1.0) != 0.0) return 17;
    if (tanpi(0.5) != INFINITY) return 18;
    if (tanpi(0.25) != 1.0) return 19;
    if (tanpi(-0.25) != -1.0) return 20;
    if (tanpif(0.25f) != 1.0f) return 21;
    if (tanpil(0.0L) != 0.0L) return 22;

    /* asinpi / acospi / atanpi: results scaled by 1/pi */
    if (asinpi(0.0) != 0.0) return 23;
    if (asinpi(1.0) != 0.5) return 24;
    if (acospi(1.0) != 0.0) return 25;
    if (acospi(-1.0) != 1.0) return 26;
    if (acospi(0.0) != 0.5) return 27;
    if (atanpi(0.0) != 0.0) return 28;
    if (atanpi(1.0) != 0.25) return 29;
    if (asinpif(1.0f) != 0.5f) return 30;
    if (acospil(0.0L) != 0.5L) return 31;
    if (atanpil(1.0L) != 0.25L) return 32;

    /* atan2pi(y, x) = atan2(y, x)/pi */
    if (atan2pi(1.0, 1.0) != 0.25) return 33;
    if (atan2pi(1.0, -1.0) != 0.75) return 34;
    if (atan2pi(0.0, 1.0) != 0.0) return 35;
    if (atan2pi(1.0, 0.0) != 0.5) return 36;
    if (atan2pif(1.0f, 1.0f) != 0.25f) return 37;
    if (atan2pil(1.0L, -1.0L) != 0.75L) return 38;
    return 0;
}
