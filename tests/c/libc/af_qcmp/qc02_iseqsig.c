/* FIX-P2-MAN115 (RO-AF finding 5): iseqsig (7.12.17.1) is a signalling equality
   test — any NaN operand (quiet included) gives 0 and raises FE_INVALID; ordered
   operands compare without raising.  float, double, long double; +-0 equal;
   +-inf; NaN in either position. */
#include <fenv.h>
#include <math.h>
#include <stdio.h>
// FEATURES: libc.math.iseqsig libc.fenv.fetestexcept
#define T(name, e) do { feclearexcept(FE_ALL_EXCEPT); int r_ = (e); \
                  printf("%-12s %d%c\n", name, r_, fetestexcept(FE_INVALID) ? 'I' : '-'); } while (0)
int main(void)
{
    volatile float fn = NAN, f1 = 1.0f;
    volatile double dn = NAN, d1 = 1.0, d2 = 2.0, dz = 0.0, dmz = -0.0, di = INFINITY;
    volatile long double ln = NAN, l1 = 1.0L, lz = 0.0L, lmz = -0.0L;
    T("f nan,1", iseqsig(fn, f1));
    T("f 1,nan", iseqsig(f1, fn));
    T("f 1,1", iseqsig(f1, f1));
    T("d nan,nan", iseqsig(dn, dn));
    T("d 1,nan", iseqsig(d1, dn));
    T("d 1,1", iseqsig(d1, d1));
    T("d 1,2", iseqsig(d1, d2));
    T("d 0,-0", iseqsig(dz, dmz));
    T("d inf,inf", iseqsig(di, di));
    T("d inf,-inf", iseqsig(di, -di));
    T("l nan,1", iseqsig(ln, l1));
    T("l 0,-0", iseqsig(lz, lmz));
    T("l 1,1", iseqsig(l1, l1));
    return 0;
}
