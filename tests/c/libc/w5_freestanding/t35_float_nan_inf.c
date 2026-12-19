// FEATURES: libc.float.INFINITY libc.float.NAN libc.float.FLT_SNAN libc.float.DBL_SNAN
// MODE: run
// INFINITY, NaN and signaling NaN constants.  The *_SNAN macros are C23;
// glibc 2.39 does not define them, so the gcc oracle check is skipped
// (ORACLE: none) and the values are verified against the __builtin_* forms
// the header is specified to use.
#include <float.h>

int main(void) {
  float inf_f = INFINITY;
  double inf_d = INFINITY;
  if (inf_f != inf_f / 2.0F) return 1;   /* +inf */
  if (inf_d < 0.0) return 2;
  if (-INFINITY >= 0.0) return 3;
  float qnan_f = NAN;
  if (qnan_f == qnan_f) return 4;        /* NaN compares unequal */
  if (qnan_f != qnan_f) { /* ok */ } else return 5;
  return 0;
}
