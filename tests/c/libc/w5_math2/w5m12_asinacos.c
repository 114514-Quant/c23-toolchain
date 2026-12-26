// FEATURES: libc.math.asin libc.math.acos
// C23 7.12.4.1 acos / 7.12.4.2 asin: domain [-1, 1]
// ORACLE: any
#include <math.h>
#include <errno.h>
#include "aux/util.h"

int main(void) {
    /* exact points */
    if (!w5_eq_d(asin(0.0), 0.0)) return 1;
    if (!w5_eq_d(asin(-0.0), -0.0)) return 2;
    if (!w5_ulp_d(asin(1.0), 0x1.921fb54442d18p+0, 1)) return 3;    /* pi/2 */
    if (!w5_ulp_d(asin(-1.0), -0x1.921fb54442d18p+0, 1)) return 4;
    if (!w5_ulp_d(acos(1.0), 0.0, 0)) return 5;
    if (!w5_ulp_d(acos(-1.0), 0x1.921fb54442d18p+1, 1)) return 6;   /* pi */
    if (!w5_eq_d(acos(0.0), 0x1.921fb54442d18p+0)) return 7;
    /* basic values */
    if (!w5_ulp_d(asin(0.5), 0x1.0c152382d7366p-1, 1)) return 10;
    if (!w5_ulp_d(asin(0.25), 0x1.02be9ce0b87cdp-2, 1)) return 11;
    if (!w5_ulp_d(acos(0.5), 0x1.0c152382d7366p+0, 1)) return 12;
    if (!w5_ulp_d(acos(0.25), 0x1.51700e0c14b25p+0, 1)) return 13;
    /* acos(x) + asin(x) = pi/2 */
    if (!w5_ulp_d(asin(0.3) + acos(0.3), 0x1.921fb54442d18p+0, 2)) return 14;
    /* domain: |x| > 1 -> NaN + invalid */
    errno = 0;
    if (!isnan(asin(1.5))) return 20;
    if (!w5_errno_is(EDOM)) return 21;
    if (!w5_raised(FE_INVALID)) return 22;
    errno = 0;
    if (!isnan(acos(-1.5))) return 23;
    if (!w5_errno_is(EDOM)) return 24;
    if (!isnan(asin(NAN))) return 25;
    if (!isnan(acos(NAN))) return 26;
    return 0;
}
