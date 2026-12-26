// FEATURES: libc.float.FLT_DIG libc.float.DBL_DIG libc.float.LDBL_DIG libc.float.DECIMAL_DIG libc.float.FLT_DECIMAL_DIG
// MODE: run
#include <float.h>

int main(void) {
  if (FLT_DIG != 6) return 1;
  if (DBL_DIG != 15) return 2;
  if (LDBL_DIG != 18) return 3;
  if (FLT_DECIMAL_DIG != 9) return 4;
  if (DBL_DECIMAL_DIG != 17) return 5;
  if (LDBL_DECIMAL_DIG != 21) return 6;
  /* DECIMAL_DIG covers the widest supported type (long double here). */
  if (DECIMAL_DIG != LDBL_DECIMAL_DIG) return 7;
  if (DECIMAL_DIG != 21) return 8;
  /* DIG <= DECIMAL_DIG for every type. */
  if (FLT_DIG > FLT_DECIMAL_DIG) return 9;
  if (DBL_DIG > DBL_DECIMAL_DIG) return 10;
  if (LDBL_DIG > LDBL_DECIMAL_DIG) return 11;
  return 0;
}
