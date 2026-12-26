// FEATURES: libc.math.erf
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(erf(0.0), 0x0.0p+0)) return 1;
    if (!m2_eq_d(erf(-0.0), -0x0.0p+0)) return 2;
    if (!m2_ulp_d(erf(0.5), 0x1.0a7ef5c18edd2p-1, 2)) return 3;
    if (!m2_ulp_d(erf(1.0), 0x1.af767a741088bp-1, 2)) return 4;
    if (!m2_ulp_d(erf(2.0), 0x1.fd9ae142795e3p-1, 2)) return 5;
    if (!m2_ulp_d(erf(-1.0), -0x1.af767a741088bp-1, 2)) return 6;
    if (!m2_ulp_d(erf(0.1), 0x1.cca5ea24fb334p-4, 2)) return 7;
    if (!m2_ulp_d(erf(3.0), 0x1.fffd1ac4135f9p-1, 2)) return 8;
    if (!m2_eq_d(erf(INFINITY), 0x1.0000000000000p+0)) return 9;
    if (!m2_eq_d(erf(-INFINITY), -0x1.0000000000000p+0)) return 10;
    if (!isnan(erf(NAN))) return 11;
    return 0;
}
