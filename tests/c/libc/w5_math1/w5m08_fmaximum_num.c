/* ORACLE: none (C23 7.12.12.6-7 fmaximum_num/fminimum_num; NaN-ignoring) */
// FEATURES: libc.math.fmaximum_num libc.math.fmaximum_numf libc.math.fmaximum_numl libc.math.fminimum_num libc.math.fminimum_numf libc.math.fminimum_numl
#include <math.h>
// EXIT: 0
int main(void) {
    if (fmaximum_num(1.0, (double)NAN) != 1.0) return 1;
    if (fmaximum_num((double)NAN, 1.0) != 1.0) return 2;
    if (fmaximum_num(2.0, 3.0) != 3.0) return 5;
    if (fmin(2.0, 3.0) != 2.0) return 6;
    if (fminimum_num(1.0, (double)NAN) != 1.0) return 3;
    if (fminimum_num((double)NAN, 1.0) != 1.0) return 4;
    if (fminimum_num(2.0, 3.0) != 2.0) return 6;
    if (fmaximum_numf(1.0f, (float)NAN) != 1.0f) return 7;
    if (fminimum_numf(1.0f, (float)NAN) != 1.0f) return 8;
    if (fmaximum_numl(1.0L, (long double)NAN) != 1.0L) return 9;
    if (fmaximum_numl(2.0L, 3.0L) != 3.0L) return 10;
    if (fminimum_numl(2.0L, 3.0L) != 2.0L) return 11;
    return 0;
}
