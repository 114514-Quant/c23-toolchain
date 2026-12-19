/* ORACLE: glibc 2.34 */
// FEATURES: libc.math.totalorder libc.math.totalorderf libc.math.totalorderl libc.math.totalordermag libc.math.totalordermagf libc.math.totalordermagl
#include <math.h>
// EXIT: 0
int main(void) {
    double p1 = 1.0, q1 = 1.0, nz = 0.0, nnz = -0.0, n1 = -1.0, inf = INFINITY, ninf = -INFINITY;
    float fp1 = 1.0f, fq1 = 1.0f;
    long double lp1 = 1.0L, lq1 = 1.0L;
    /* totalorder: total preorder over all values, -0 < +0 */
    if (!totalorder(&p1, &q1)) return 1;
    if (totalorder(&nnz, &nz) == 0) return 2;   /* -0 < +0 */
    if (totalorder(&nz, &nnz)) return 3;
    if (totalorder(&n1, &p1) == 0) return 4;    /* -1 < 1 */
    if (totalorder(&p1, &n1)) return 5;
    if (totalorder(&ninf, &p1) == 0) return 6;  /* -inf < 1 */
    if (totalorder(&inf, &p1)) return 7;        /* +inf > 1 */
    /* float / long double variants */
    if (!totalorderf(&fp1, &fq1)) return 8;
    if (!totalorderl(&lp1, &lq1)) return 9;
    /* totalordermag: strict order by magnitude, sign ignored
       (zero-magnitude ties avoided: glibc 2.34 returns true for both
       orderings of equal magnitudes) */
    if (!totalordermag(&p1, &inf)) return 10;    /* 1 < inf */
    if (totalordermag(&inf, &p1)) return 11;     /* inf > 1 */
    if (!totalordermag(&n1, &inf)) return 12;    /* |-1| < |inf| */
    if (!totalordermagf(&fp1, &fq1)) return 14;
    if (!totalordermagl(&lp1, &lq1)) return 15;
    return 0;
}
