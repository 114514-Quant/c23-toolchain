// FEATURES: libc.math.sin
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(sin(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(sin(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(sin(1.0), 0x1.aed548f090ceep-1, 2)) return 3;
    if (!m2_ulp_d(sin(-1.0), -0x1.aed548f090ceep-1, 2)) return 4;
    if (!m2_ulp_d(sin(0.5), 0x1.eaee8744b05f0p-2, 2)) return 5;
    if (!m2_ulp_d(sin(2.0), 0x1.d18f6ead1b446p-1, 2)) return 6;
    if (!m2_ulp_d(sin(3.0), 0x1.210386db6d55bp-3, 2)) return 7;
    if (!m2_ulp_d(sin(10.0), -0x1.1689ef5f34f52p-1, 2)) return 8;
    if (!m2_ulp_d(sin(100.0), -0x1.03425b78c4db8p-1, 2)) return 9;
    if (!m2_ulp_d(sin(1e6), -0x1.6664b2568d867p-2, 2)) return 10;
    if (!m2_ulp_d(sin(-0.5), -0x1.eaee8744b05f0p-2, 2)) return 11;
    if (!isnan(sin(INFINITY))) return 12;
    if (!isnan(sin(-INFINITY))) return 13;
    if (!isnan(sin(NAN))) return 14;
    return 0;
}
