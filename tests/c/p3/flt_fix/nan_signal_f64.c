/* NaN comparisons: ordered operators (<, <=, >, >=) must raise FE_INVALID,
   == and != are quiet.  f64 path (comisd). */
// FEATURES: libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <math.h>
#include <fenv.h>
volatile double qn;
volatile double one = 1.0;
static int raised(void) { return fetestexcept(FE_INVALID) != 0; }
int main(void) {
    qn = 0.0 / 0.0;
    feclearexcept(FE_ALL_EXCEPT);
    if (qn < one) return 1;
    if (!raised()) return 2;             /* < raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (one < qn) return 3;
    if (!raised()) return 4;             /* reversed operands raise too */
    feclearexcept(FE_ALL_EXCEPT);
    if (qn <= one) return 5;
    if (!raised()) return 6;             /* <= raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (one >= qn) return 7;
    if (!raised()) return 8;             /* >= raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (qn == qn) return 9;
    if (raised()) return 10;             /* == quiet */
    feclearexcept(FE_ALL_EXCEPT);
    if (!(qn != qn)) return 11;
    if (raised()) return 12;             /* != quiet */
    return 0;
}
