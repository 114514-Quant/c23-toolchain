/* NaN comparisons on long double (x87): fucomip is quiet, so the ordered
   operators must raise FE_INVALID explicitly (comisd on a QNaN). */
// FEATURES: lang.type.long-double lang.type.nan-inf libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept
#include <math.h>
#include <fenv.h>
volatile long double qn;
volatile long double one = 1.0L;
static int raised(void) { return fetestexcept(FE_INVALID) != 0; }
int main(void) {
    qn = 0.0L / 0.0L;
    feclearexcept(FE_ALL_EXCEPT);
    if (qn < one) return 1;
    if (!raised()) return 2;             /* < raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (one > qn) return 3;
    if (!raised()) return 4;             /* > raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (qn == qn) return 5;
    if (raised()) return 6;              /* == quiet */
    feclearexcept(FE_ALL_EXCEPT);
    if (!(qn != qn)) return 7;
    if (raised()) return 8;              /* != quiet */
    return 0;
}
