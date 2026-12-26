// FEATURES: lang.expr.conditional
// ORACLE: any
/* the result type follows the usual arithmetic conversions of the 2nd/3rd operands */
#include <stdio.h>
int main(void) {
  /* int vs unsigned int -> unsigned */
  printf("%u\n", 0 ? 1u : 0u - 1u);
  /* int vs double -> double */
  printf("%d\n", (int)(0 ? 1 : 2.9));
  printf("%d\n", (int)(1 ? 1 : 2.9));
  /* int vs long -> long */
  long big = 1000000000L;
  printf("%ld\n", 0 ? 1 : big);
  /* both branches evaluated type-wise, only one value-wise */
  printf("%d\n", (int)(0 ? 1 : 2.5) + (int)(1 ? 1 : 2.5));
  return 0;
}
