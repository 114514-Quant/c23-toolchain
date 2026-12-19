/* ORACLE: none (glibc 2.34 lacks the fmaximum/fminimum families) */
// FEATURES: libc.math.fmaximum libc.math.fmaximumf libc.math.fmaximuml libc.math.fminimum libc.math.fminimumf libc.math.fminimuml libc.math.fmaximum_num libc.math.fmaximum_numf libc.math.fmaximum_numl libc.math.fminimum_num libc.math.fminimum_numf libc.math.fminimum_numl libc.math.fmaximum_mag libc.math.fmaximum_magf libc.math.fmaximum_magl libc.math.fminimum_mag libc.math.fminimum_magf libc.math.fminimum_magl libc.math.fmaximum_mag_num libc.math.fmaximum_mag_numf libc.math.fmaximum_mag_numl libc.math.fminimum_mag_num libc.math.fminimum_mag_numf libc.math.fminimum_mag_numl
#include <math.h>
// EXIT: 0
int main(void) {
    /* fmaximum / fminimum: NaN-propagating max/min */
    if (fmaximum(2.0, 3.0) != 3.0) return 1;
    if (fminimum(2.0, 3.0) != 2.0) return 2;
    if (!isnan(fmaximum(1.0, NAN))) return 3;
    if (!isnan(fminimum(NAN, 1.0))) return 4;
    if (fmaximumf(2.0f, 3.0f) != 3.0f) return 5;
    if (fminimuml(2.0L, 3.0L) != 2.0L) return 6;
    /* fmaximum(+0,-0) = +0, fminimum(+0,-0) = -0 */
    if (signbit(fmaximum(0.0, -0.0))) return 7;
    if (signbit(fminimum(0.0, -0.0)) == 0) return 8;

    /* _num variants: NaN-ignoring */
    if (fmaximum_num(1.0, NAN) != 1.0) return 9;
    if (fmaximum_num(NAN, 1.0) != 1.0) return 10;
    if (fminimum_num(1.0, NAN) != 1.0) return 11;
    if (fminimum_num(NAN, 1.0) != 1.0) return 12;
    if (fmaximum_num(2.0, 3.0) != 3.0) return 13;
    if (fminimum_num(2.0, 3.0) != 2.0) return 14;
    if (fmaximum_numf(1.0f, NAN) != 1.0f) return 15;
    if (fminimum_numl(NAN, 1.0L) != 1.0L) return 16;
    if (!isnan(fmaximum_num(NAN, NAN))) return 17;

    /* _mag variants: compare magnitudes, NaN propagates */
    if (fmaximum_mag(-5.0, 2.0) != -5.0) return 18;
    if (fminimum_mag(-5.0, 2.0) != 2.0) return 19;
    if (fmaximum_mag(5.0, -2.0) != 5.0) return 20;
    if (fminimum_mag(5.0, -2.0) != -2.0) return 21;
    if (!isnan(fmaximum_mag(NAN, 1.0))) return 22;
    if (fmaximum_magf(-5.0f, 2.0f) != -5.0f) return 23;
    if (fminimum_magl(5.0L, -2.0L) != -2.0L) return 24;

    /* _mag_num variants: magnitude + NaN-ignoring */
    if (fmaximum_mag_num(-5.0, NAN) != -5.0) return 25;
    if (fminimum_mag_num(NAN, 2.0) != 2.0) return 26;
    if (fmaximum_mag_num(-5.0, 2.0) != -5.0) return 27;
    if (fminimum_mag_num(-5.0, 2.0) != 2.0) return 28;
    if (fmaximum_mag_numf(-5.0f, 2.0f) != -5.0f) return 29;
    if (fminimum_mag_numl(5.0L, -2.0L) != -2.0L) return 30;
    return 0;
}
