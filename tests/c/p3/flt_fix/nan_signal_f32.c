/* NaN comparisons: ordered operators (<, <=, >, >=) must raise FE_INVALID,
   == and != are quiet.  f32 path (comiss). */
// FEATURES: lang.type.nan-inf libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <math.h>
#include <fenv.h>
volatile float qnan;
volatile float one = 1.0f;
static int raised(void) { return fetestexcept(FE_INVALID) != 0; }
int main(void) {
    qnan = 0.0f / 0.0f;
    feclearexcept(FE_ALL_EXCEPT);
    if (raised()) return 1;              /* starts clear */
    if (qnan < one) return 2;
    if (!raised()) return 3;             /* < raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (one > qnan) return 4;
    if (!raised()) return 5;             /* > raises */
    feclearexcept(FE_ALL_EXCEPT);
    if (qnan == qnan) return 6;
    if (raised()) return 7;              /* == quiet */
    feclearexcept(FE_ALL_EXCEPT);
    if (!(qnan != qnan)) return 8;
    if (raised()) return 9;              /* != quiet */
    return 0;
}
