// ORACLE: none — exact C23 values (7.12.6.10 frexp via tgmath macro)
// FEATURES: libc.tgmath.frexp
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    int e;
    /* frexp(8, &e) == 0.5, e == 4: 8 == 0.5 * 2^4 */
    CHK(frexp(8.0, &e) == 0.5);
    CHK(e == 4);
    /* frexp(0, &e) == 0, e == 0 */
    CHK(frexp(0.0, &e) == 0.0);
    CHK(e == 0);
    /* float dispatch */
    {
        int ef;
        float m = frexp(24.0f, &ef);
        CHK(m == 0.75f);
        CHK(ef == 5);
    }
    /* long double dispatch */
    {
        int el;
        long double m = frexp(96.0L, &el);
        CHK(m == 0.75L);
        CHK(el == 7);
    }
    /* integer argument promotes to the double version */
    {
        int ei;
        double m = frexp(32, &ei);
        CHK(m == 0.5);
        CHK(ei == 6);
    }
    /* round-trip: ldexp(m, e) == x */
    {
        double x = 1234.5;
        int ex;
        double m = frexp(x, &ex);
        CHK(ldexp(m, ex) == x);
    }
    printf("0\n");
    return 0;
}
