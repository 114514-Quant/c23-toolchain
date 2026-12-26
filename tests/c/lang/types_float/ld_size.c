// FEATURES: lang.type.long-double
// MODE: run
// long double: size, alignment, float.h properties
#include <float.h>
#include <stdio.h>

int main(void) {
  printf("%zu\n", sizeof(long double));
  printf("%zu\n", _Alignof(long double));
  printf("%zu\n", sizeof(1.0L));
  printf("%d\n", LDBL_MANT_DIG);
  printf("%d\n", LDBL_DIG);
  printf("%d\n", FLT_MANT_DIG);
  printf("%d\n", DBL_MANT_DIG);
  printf("%d\n", FLT_RADIX);
  printf("%d\n", (int)FLT_EVAL_METHOD);
  printf("%d\n", DECIMAL_DIG);
  long double x = 1.0L;
  printf("%d\n", x > 0.5L);
  printf("%d\n", (int)(x == 1.0));
  return 0;
}
