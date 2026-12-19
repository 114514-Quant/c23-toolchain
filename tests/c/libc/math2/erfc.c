// FEATURES: libc.math.erfc
// EXIT: 0
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!m2_eq_d(erfc(0.0), 0x1.0000000000000p+0)) return 1;
    if (!m2_eq_d(erfc(-0.0), 0x1.0000000000000p+0)) return 2;
    if (!m2_ulp_d(erfc(0.5), 0x1.eb02147ce245cp-2, 2)) return 3;
    if (!m2_ulp_d(erfc(1.0), 0x1.4226162fbddd5p-3, 2)) return 4;
    if (!m2_ulp_d(erfc(2.0), 0x1.328f5ec350e66p-8, 2)) return 5;
    if (!m2_ulp_d(erfc(4.0), 0x1.08ddd13bd35e7p-26, 2)) return 6;
    if (!m2_ulp_d(erfc(-1.0), 0x1.d7bb3d3a08446p+0, 2)) return 7;
    if (!m2_ulp_d(erfc(-2.0), 0x1.fecd70a13caf2p+0, 2)) return 8;
    if (!m2_eq_d(erfc(INFINITY), 0x0.0p+0)) return 9;
    if (!m2_eq_d(erfc(-INFINITY), 0x1.0000000000000p+1)) return 10;
    if (!isnan(erfc(NAN))) return 11;
    return 0;
}
