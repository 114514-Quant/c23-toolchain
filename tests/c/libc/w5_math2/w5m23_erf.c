// FEATURES: libc.math.erf libc.math.erfc
// C23 7.12.8.1-7.12.8.2 erf/erfc
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_d(erf(1.0), 0x1.af767a741088bp-1, 2)) return 1;
    if (!w5_ulp_d(erf(2.0), 0x1.fd9ae142795e3p-1, 2)) return 2;
    if (!w5_ulp_d(erf(-1.0), -0x1.af767a741088bp-1, 2)) return 3;
    if (!w5_eq_d(erf(0.0), 0.0)) return 4;
    if (!w5_eq_d(erf(-0.0), -0.0)) return 5;
    /* erf is odd, bounded by +-1 */
    if (!(fabs(erf(1.0)) < 1.0)) return 6;
    if (!w5_ulp_d(erf(6.0), 1.0, 1)) return 7;
    if (!w5_ulp_d(erf(-6.0), -1.0, 1)) return 8;

    if (!w5_ulp_d(erfc(1.0), 0x1.4226162fbddd5p-3, 2)) return 9;
    if (!w5_ulp_d(erfc(2.0), 0x1.328f5ec350e66p-8, 2)) return 10;
    if (!w5_ulp_d(erfc(5.0), 0x1.b0c1a759f773ap-40, 4)) return 11;
    /* erfc(-x) = 2 - erfc(x) */
    if (!w5_ulp_d(erfc(-1.0), 2.0 - 0x1.4226162fbddd5p-3, 2)) return 12;
    if (!w5_eq_d(erfc(0.0), 1.0)) return 13;
    /* erfc(inf) = 0, erfc(-inf) = 2 */
    if (!w5_eq_d(erfc(INFINITY), 0.0)) return 14;
    if (!w5_ulp_d(erfc(-INFINITY), 2.0, 0)) return 15;
    /* erf(x) + erfc(x) == 1 */
    if (!w5_ulp_d(erf(0.5) + erfc(0.5), 1.0, 2)) return 16;
    return 0;
}
