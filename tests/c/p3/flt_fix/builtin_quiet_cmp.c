/* __builtin_isgreater family: quiet comparisons performed in the common real
   type.  Each argument is evaluated exactly once; with a NaN operand every
   builtin except __builtin_isunordered yields 0 and none raises FE_INVALID. */
// FEATURES: lang.gnu.builtins libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <fenv.h>
volatile double qn;
volatile double one = 1.0;
volatile float fone = 1.0f;
volatile long double lone = 1.0L;
static int calls;
static double bump(double v) { ++calls; return v; }
static int raised(void) { return fetestexcept(FE_INVALID) != 0; }
int main(void) {
    qn = 0.0 / 0.0;
    /* ordinary operands: exact semantics of the C11 macros */
    if (!__builtin_isgreater(2.0, 1.0)) return 1;
    if (__builtin_isgreater(1.0, 2.0) || __builtin_isgreater(1.0, 1.0)) return 2;
    if (!__builtin_isgreaterequal(1.0, 1.0) || !__builtin_isgreaterequal(2.0, 1.0)) return 3;
    if (__builtin_isgreaterequal(1.0, 2.0)) return 4;
    if (!__builtin_isless(1.0, 2.0)) return 5;
    if (__builtin_isless(2.0, 1.0) || __builtin_isless(1.0, 1.0)) return 6;
    if (!__builtin_islessequal(1.0, 1.0) || !__builtin_islessequal(1.0, 2.0)) return 7;
    if (__builtin_islessequal(2.0, 1.0)) return 8;
    if (!__builtin_islessgreater(1.0, 2.0) || !__builtin_islessgreater(2.0, 1.0)) return 9;
    if (__builtin_islessgreater(1.0, 1.0)) return 10;
    if (__builtin_isunordered(1.0, 2.0) || __builtin_isunordered(1.0, 1.0)) return 11;
    /* NaN operands: quiet -- 0 without FE_INVALID, isunordered true */
    feclearexcept(FE_ALL_EXCEPT);
    if (__builtin_isgreater(qn, one) || __builtin_isgreater(one, qn)) return 12;
    if (__builtin_isgreaterequal(qn, one) || __builtin_isgreaterequal(one, qn)) return 13;
    if (__builtin_isless(qn, one) || __builtin_isless(one, qn)) return 14;
    if (__builtin_islessequal(qn, one) || __builtin_islessequal(one, qn)) return 15;
    if (__builtin_islessgreater(qn, one) || __builtin_islessgreater(one, qn)) return 16;
    if (!__builtin_isunordered(qn, one) || !__builtin_isunordered(one, qn) ||
        !__builtin_isunordered(qn, qn)) return 17;
    if (raised()) return 18;
    /* each argument is evaluated exactly once */
    calls = 0;
    if (!__builtin_isgreater(bump(2.0), bump(1.0))) return 19;
    if (calls != 2) return 20;
    /* mixed argument types convert to the common real type */
    if (!__builtin_isless(fone, 2.0)) return 21;
    if (!__builtin_isunordered(fone, qn)) return 22;
    if (!__builtin_isgreater(2.0L, lone)) return 23;
    if (!__builtin_islessequal(lone, 1.0L)) return 24;
    return 0;
}
