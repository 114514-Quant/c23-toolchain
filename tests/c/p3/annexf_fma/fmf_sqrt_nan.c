/* fmf_sqrt_nan
   sqrt/sqrtf/sqrtl domain errors: the returned default NaN for x < 0 and
   x = -inf must carry the sign bit (the x86 "indefinite" pattern, matching
   gcc + glibc), sqrt(-0) = -0 with no exception, qNaN inputs pass through
   bitwise, sNaN inputs raise FE_INVALID.  All four rounding modes covered.
   Expected values are host gcc + glibc output (-fno-builtin), never
   hand-computed. */
// FEATURES: libc.math.sqrt libc.math.sqrtf libc.math.sqrtl libc.fenv.fesetround libc.fenv.fetestexcept libc.fenv.feclearexcept
// ORACLE: none
#include "fmf_fenv.h"

static const int af_modes[4] = { FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO };

int main(void) {
  char id[16];
  int mi;
  for (mi = 0; mi < 4; mi++) {
    fesetround(af_modes[mi]);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0xfff0000000000000ull);  /* -inf */
    sprintf(id, "d%c1", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c1f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0x8000000000000000ull | 0x3ff0000000000000ull);  /* -1.0 */
    sprintf(id, "d%c2", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c2f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0x8000000000000001ull);  /* -min subnormal */
    sprintf(id, "d%c3", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c3f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0x8000000000000000ull);  /* -0 */
    sprintf(id, "d%c4", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c4f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0x7ff8000000000000ull);  /* qNaN */
    sprintf(id, "d%c5", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c5f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0xfff8000000000000ull);  /* -qNaN */
    sprintf(id, "d%c6", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c6f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile double va = af_mk_d(0x7ff0000000000001ull);  /* sNaN */
    sprintf(id, "d%c7", (char)('a' + mi));
    af_d(id, sqrt(va)); }
    sprintf(id, "d%c7f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0xff800000u);  /* -inf */
    sprintf(id, "f%c1", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c1f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0x80000000u | 0x3f800000u);  /* -1.0f */
    sprintf(id, "f%c2", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c2f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0x80000001u);  /* -denormal */
    sprintf(id, "f%c3", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c3f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0x80000000u);  /* -0 */
    sprintf(id, "f%c4", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c4f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0x7fc00000u);  /* qNaN */
    sprintf(id, "f%c5", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c5f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0xffc00000u);  /* -qNaN */
    sprintf(id, "f%c6", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c6f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile float va = af_mk_f(0x7f800001u);  /* sNaN */
    sprintf(id, "f%c7", (char)('a' + mi));
    af_f(id, sqrtf(va)); }
    sprintf(id, "f%c7f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0xffff, 0x8000000000000000ull);  /* -inf */
    sprintf(id, "l%c1", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c1f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x8000 | 0x3fff, 0x8000000000000000ull);  /* -1.0L */
    sprintf(id, "l%c2", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c2f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x8000, 0x0000000000000001ull);  /* -min subnormal */
    sprintf(id, "l%c3", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c3f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x8000, 0x0000000000000000ull);  /* -0 */
    sprintf(id, "l%c4", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c4f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x7fff, 0xc000000000000000ull);  /* qNaN */
    sprintf(id, "l%c5", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c5f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0xffff, 0xc000000000000000ull);  /* -qNaN */
    sprintf(id, "l%c6", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c6f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x7fff, 0x0000000000000001ull);  /* sNaN */
    sprintf(id, "l%c7", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c7f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x7fff, 0x8000000000000000ull);  /* +inf */
    sprintf(id, "l%c8", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c8f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x0000, 0x0000000000000000ull);  /* +0 */
    sprintf(id, "l%c9", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c9f", (char)('a' + mi));
    af_flags(id);
    feclearexcept(FE_ALL_EXCEPT);
    { volatile long double va = af_mk_l(0x7ffe, 0xffffffffffffffffull);  /* LDBL_MAX */
    sprintf(id, "l%c10", (char)('a' + mi));
    af_l(id, sqrtl(va)); }
    sprintf(id, "l%c10f", (char)('a' + mi));
    af_flags(id);
  }
  return 0;
}
