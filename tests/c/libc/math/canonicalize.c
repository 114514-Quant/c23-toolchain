/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.canonicalize libc.math.canonicalizef libc.math.canonicalizel
#include <math.h>
// EXIT: 0
int main(void) {
    double x = 1.5, y;
    float xf = 2.5f, yf;
    long double xl = 3.5L, yl;
    int r;

    /* finite values canonicalize to themselves */
    r = canonicalize(&y, &x);
    if (r != 0) return 1;
    if (y != 1.5) return 2;

    r = canonicalizef(&yf, &xf);
    if (r != 0) return 3;
    if (yf != 2.5f) return 4;

    r = canonicalizel(&yl, &xl);
    if (r != 0) return 5;
    if (yl != 3.5L) return 6;

    /* zeros: -0 canonicalizes to a zero (sign preserved for binary formats) */
    {
        double nz = -0.0, z;
        if (canonicalize(&z, &nz) != 0) return 7;
        if (z != 0.0) return 8;
    }

    /* NaN canonicalizes to some NaN */
    {
        double n = NAN, m;
        if (canonicalize(&m, &n) != 0) return 10;
        if (!isnan(m)) return 11;
    }

    /* infinity canonicalizes to infinity */
    {
        double i = INFINITY, o;
        if (canonicalize(&o, &i) != 0) return 12;
        if (!isinf(o)) return 13;
    }
    return 0;
}
