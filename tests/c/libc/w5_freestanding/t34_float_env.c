// FEATURES: libc.float.FLT_ROUNDS libc.float.FLT_EVAL_METHOD libc.float.FLT_IS_IEC_60559
// MODE: run
// Rounding, evaluation method, IEC 60559 conformance and subnormal support.
#include <float.h>

int main(void) {
  if (FLT_ROUNDS != 1) return 1;   /* round-to-nearest */
  if (FLT_EVAL_METHOD != 0) return 2;
  if (FLT_IS_IEC_60559 != 1) return 3;
  if (DBL_IS_IEC_60559 != 1) return 4;
  if (LDBL_IS_IEC_60559 != 1) return 5;
  if (FLT_HAS_SUBNORM != 1) return 6;
  if (DBL_HAS_SUBNORM != 1) return 7;
  if (LDBL_HAS_SUBNORM != 1) return 8;
  return 0;
}
