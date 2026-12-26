// FEATURES: libc.math.sin libc.math.cos
// C23 7.12.4.5 sin / 7.12.4.7 cos
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    /* exact special points */
    if (!w5_eq_d(sin(0.0), 0.0)) return 1;
    if (!w5_eq_d(sin(-0.0), -0.0)) return 2;
    if (!w5_eq_d(cos(0.0), 1.0)) return 3;
    if (!w5_eq_d(cos(-0.0), 1.0)) return 4;
    /* basic values */
    if (!w5_ulp_d(sin(0.5), 0x1.eaee8744b05f0p-2, 1)) return 10;
    if (!w5_ulp_d(sin(1.0), 0x1.aed548f090ceep-1, 1)) return 11;
    if (!w5_ulp_d(sin(2.0), 0x1.d18f6ead1b446p-1, 2)) return 12;
    if (!w5_ulp_d(sin(10.0), -0x1.1689ef5f34f52p-1, 1)) return 13;
    if (!w5_ulp_d(sin(100.0), -0x1.03425b78c4db8p-1, 2)) return 14;
    if (!w5_ulp_d(sin(1e6), -0x1.6664b2568d867p-2, 2)) return 15;
    if (!w5_ulp_d(cos(0.5), 0x1.c1528065b7d50p-1, 1)) return 16;
    if (!w5_ulp_d(cos(1.0), 0x1.14a280fb5068cp-1, 1)) return 17;
    if (!w5_ulp_d(cos(2.0), -0x1.aa22657537205p-2, 1)) return 18;
    if (!w5_ulp_d(cos(10.0), -0x1.ad9ac890c6b1fp-1, 1)) return 19;
    if (!w5_ulp_d(cos(100.0), 0x1.b981dbf665fdfp-1, 2)) return 20;
    /* identity sin^2 + cos^2 = 1 */
    {
        double s = sin(0.7), c = cos(0.7);
        if (!w5_ulp_d(s * s + c * c, 1.0, 2)) return 21;
    }
    /* specials */
    if (!isnan(sin(NAN))) return 22;
    if (!isnan(cos(NAN))) return 23;
    if (!isnan(sin(INFINITY))) return 24;   /* domain error -> NaN */
    if (!isnan(cos(INFINITY))) return 25;
    return 0;
}
