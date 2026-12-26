/* ORACLE: none (C23 7.12.12.8-10 fmaximum_mag/fminimum_mag; equal-magnitude case unspecified, not tested) */
// FEATURES: libc.math.fmaximum_mag libc.math.fmaximum_magf libc.math.fmaximum_magl libc.math.fminimum_mag libc.math.fminimum_magf libc.math.fminimum_magl
#include <math.h>
// EXIT: 0
int main(void) {
    if (fmaximum_mag(2.0, 3.0) != 3.0) return 1;
    if (fmaximum_mag(-3.0, 2.0) != -3.0) return 2;
    if (fmaximum_mag(3.0, -2.0) != 3.0) return 3;
    if (fminimum_mag(2.0, 3.0) != 2.0) return 4;
    if (fminimum_mag(-1.0, 2.0) != -1.0) return 5;
    if (fminimum_mag(3.0, -2.0) != -2.0) return 6;
    /* NaN propagates */
    if (!isnan(fmaximum_mag(1.0, (double)NAN))) return 3;
    if (!isnan(fminimum_mag((double)NAN, 1.0))) return 4;
    if (fmaximum_magf(-3.0f, 2.0f) != -3.0f) return 7;
    if (fminimum_magf(-1.0f, 2.0f) != -1.0f) return 8;
    if (fmaximum_magl(-3.0L, 2.0L) != -3.0L) return 9;
    if (fminimum_magl(-1.0L, 2.0L) != -1.0L) return 10;
    return 0;
}
