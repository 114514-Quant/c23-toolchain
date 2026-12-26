// FEATURES: libc.float.FLT_IS_IEC_60559 libc.float.FLT_EVAL_METHOD libc.float.FLT_ROUNDS
// MODE: run
#include <float.h>

int main(void) {
  /* All three types are IEC 60559 (IEEE 754) formats. */
  if (FLT_IS_IEC_60559 != 1) return 1;
  if (DBL_IS_IEC_60559 != 1) return 2;
  if (LDBL_IS_IEC_60559 != 0) return 3;
  /* Operations are evaluated in the type itself (SSE2, no excess precision). */
  if (FLT_EVAL_METHOD != 0) return 4;
  /* Default rounding is to nearest, ties to even. */
  if (FLT_ROUNDS != 1) return 5;
  /* Subnormals are supported (obsolescent macros, kept for completeness). */
  if (FLT_HAS_SUBNORM != 1) return 6;
  if (DBL_HAS_SUBNORM != 1) return 7;
  if (LDBL_HAS_SUBNORM != 1) return 8;
  /* Ties-to-even is observable: 1 + 2^-p/2 rounds back to 1. */
  if (1.0f + 0x1p-24f != 1.0f) return 9;
  return 0;
}
