/* ORACLE: glibc 2.34 (remquo, C23 7.12.10.3; low bits of quotient) */
// FEATURES: libc.math.remquo libc.math.remquof libc.math.remquol
#include <math.h>
// EXIT: 0
int main(void) {
    int q;
    /* 13/4 = 3.25 -> n=3, r=1, q low bits 3 */
    if (remquo(13.0, 4.0, &q) != 1.0 || (q & 7) != 3) return 1;
    /* 14/4 = 3.5 -> n=4, r=-2, q low bits 4 */
    if (remquo(14.0, 4.0, &q) != -2.0 || (q & 7) != 4) return 2;
    /* 15/4 = 3.75 -> n=4, r=-1, q low bits 4 */
    if (remquo(15.0, 4.0, &q) != -1.0 || (q & 7) != 4) return 3;
    /* negative x: -13/4 = -3.25 -> n=-3, r=-1, q low bits 3 */
    if (remquo(-13.0, 4.0, &q) != -1.0) return 4;
    /* negative y: 13/-4 -> n=-3, r=1 */
    if (remquo(13.0, -4.0, &q) != 1.0) return 5;
    /* quotient bit 0 reflects odd/even of n */
    if (remquo(9.0, 2.0, &q) != 1.0 || (q & 1) != 0) return 6;
    if (remquo(11.0, 2.0, &q) != -1.0 || (q & 1) != 0) return 7;
    if (remquof(13.0f, 4.0f, &q) != 1.0f) return 8;
    if (remquol(13.0L, 4.0L, &q) != 1.0L) return 9;
    return 0;
}
