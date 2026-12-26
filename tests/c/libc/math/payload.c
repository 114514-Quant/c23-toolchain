/* NaN payload functions, C23 7.12.11.x / F.10.13:
   double getpayload(const double *x); int setpayload(double *res, double pl);
   int setpayloadsig(double *res, double pl).  Validated against glibc 2.39 with -D_GNU_SOURCE
   (glibc declares these only under _GNU_SOURCE, so the default oracle run cannot check it). */
// ORACLE: none
// FEATURES: libc.math.getpayload libc.math.getpayloadf libc.math.getpayloadl libc.math.setpayload libc.math.setpayloadf libc.math.setpayloadl libc.math.setpayloadsig libc.math.setpayloadsigf libc.math.setpayloadsigl
#include <math.h>
// EXIT: 0
int main(void) {
    double x;
    float xf;
    long double xl;

    /* payload 0 gives a quiet NaN whose payload reads back as 0 */
    if (setpayload(&x, 0.0) != 0) return 1;
    if (!isnan(x)) return 2;
    if (issignaling(x)) return 3;
    if (getpayload(&x) != 0.0) return 4;
    if (setpayloadf(&xf, 0.0f) != 0) return 5;
    if (!isnan(xf) || getpayloadf(&xf) != 0.0f) return 6;

    /* small integral payloads round-trip */
    if (setpayload(&x, 42.0) != 0) return 7;
    if (!isnan(x) || getpayload(&x) != 42.0) return 8;
    if (setpayloadf(&xf, 7.0f) != 0) return 9;
    if (!isnan(xf) || getpayloadf(&xf) != 7.0f) return 10;
    if (setpayloadl(&xl, 3.0L) != 0) return 11;
    if (!isnan(xl) || getpayloadl(&xl) != 3.0L) return 12;

    /* invalid payloads (negative, non-integral) are rejected: nonzero result, *res = +0 */
    if (setpayload(&x, -1.0) == 0) return 13;
    if (x != 0.0 || signbit(x)) return 14;
    if (setpayload(&x, 1.5) == 0) return 15;

    /* setpayloadsig: payload 0 is not valid for a signaling NaN; payload 1 is */
    if (setpayloadsig(&x, 0.0) == 0) return 16;
    if (setpayloadsig(&x, 1.0) != 0) return 17;
    if (!isnan(x) || !issignaling(x)) return 18;
    if (setpayloadsigf(&xf, 5.0f) != 0) return 19;
    if (!issignaling(xf) || getpayloadf(&xf) != 5.0f) return 20;
    return 0;
}
