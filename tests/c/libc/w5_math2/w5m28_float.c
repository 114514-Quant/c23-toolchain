// FEATURES: libc.math.expf libc.math.logf libc.math.sqrtf libc.math.sinf libc.math.powf
// C23 7.12.4/7.12.6/7.12.7 float variants
// ORACLE: any
#include <math.h>
#include "aux/util.h"

int main(void) {
    if (!w5_ulp_f(expf(0.5f), 0x1.a61298p+0f, 2)) return 1;
    if (expf(0.0f) != 1.0f) return 2;
    if (!w5_ulp_f(expf(1.0f), 0x1.5bf0a8p+1f, 2)) return 3;

    if (!w5_ulp_f(logf(3.0f), 0x1.193ea8p+0f, 2)) return 4;
    if (logf(1.0f) != 0.0f) return 5;
    if (!isnan(logf(-1.0f))) return 6;

    if (sqrtf(4.0f) != 2.0f) return 7;
    if (!w5_ulp_f(sqrtf(2.0f), 0x1.6a09e8p+0f, 2)) return 8;
    if (!isnan(sqrtf(-2.0f))) return 9;

    if (!w5_ulp_f(sinf(1.0f), 0x1.aed548p-1f, 2)) return 10;
    if (sinf(0.0f) != 0.0f) return 11;
    if (!w5_ulp_f(sinf(-1.0f), -0x1.aed548p-1f, 2)) return 12;

    if (!w5_ulp_f(powf(2.0f, 10.0f), 1024.0f, 2)) return 13;
    if (powf(2.0f, 0.5f) * powf(2.0f, 0.5f) - 2.0f > 1e-5f) return 14;
    if (!isnan(powf(-1.0f, 0.5f))) return 15;
    return 0;
}
