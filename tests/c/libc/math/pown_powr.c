/* ORACLE: none (glibc 2.34 lacks pown/powr/rootn/rsqrt) */
// FEATURES: libc.math.pown libc.math.pownf libc.math.pownl libc.math.powr libc.math.powrf libc.math.powrl libc.math.rootn libc.math.rootnf libc.math.rootnl libc.math.rsqrt libc.math.rsqrtf libc.math.rsqrtl
#include <math.h>
// EXIT: 0
int main(void) {
    /* pown: integer exponent, exact for negative bases */
    if (pown(2.0, 10) != 1024.0) return 1;
    if (pown(-2.0, 3) != -8.0) return 2;
    if (pown(-2.0, 2) != 4.0) return 3;
    if (pown(2.0, 0) != 1.0) return 4;
    if (pown(2.0, -2) != 0.25) return 5;
    if (pownf(2.0f, 3) != 8.0f) return 6;
    if (pownf(-2.0f, 3) != -8.0f) return 7;
    if (pownl(2.0L, 4) != 16.0L) return 8;
    if (pownl(-2.0L, 3) != -8.0L) return 9;

    /* powr: x > 0 domain */
    if (powr(2.0, 3.0) != 8.0) return 10;
    if (powr(2.0, -1.0) != 0.5) return 11;
    if (powr(1.0, 0.0) != 1.0) return 12;
    if (powr(4.0, 0.5) != 2.0) return 13;
    if (!isnan(powr(-1.0, 0.5))) return 14;   /* x < 0: NaN */
    if (powr(0.0, 1.0) != 0.0) return 15;
    if (powrf(2.0f, 3.0f) != 8.0f) return 16;
    if (powrl(2.0L, 3.0L) != 8.0L) return 17;

    /* rootn: n-th root, odd n of negative is negative */
    if (rootn(8.0, 3) != 2.0) return 18;
    if (rootn(-27.0, 3) != -3.0) return 19;
    if (rootn(16.0, 2) != 4.0) return 20;
    if (rootn(16.0, 4) != 2.0) return 21;
    if (rootnf(27.0f, 3) != 3.0f) return 22;
    if (rootnl(-8.0L, 3) != -2.0L) return 23;
    if (!isnan(rootn(-16.0, 2))) return 24;   /* even root of negative */

    /* rsqrt: 1/sqrt */
    if (rsqrt(4.0) != 0.5) return 25;
    if (rsqrt(1.0) != 1.0) return 26;
    if (rsqrt(16.0) != 0.25) return 27;
    if (rsqrtf(4.0f) != 0.5f) return 28;
    if (rsqrtl(16.0L) != 0.25L) return 29;
    if (!isinf(rsqrt(0.0))) return 30;
    return 0;
}
