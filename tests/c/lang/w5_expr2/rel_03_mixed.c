// FEATURES: lang.expr.relational lang.type.uac
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* usual arithmetic conversions: int vs unsigned int goes unsigned */
  int i = -1;
  unsigned u = 1;
  printf("%d\n", i < u);
  /* 64-bit long can represent every unsigned int, so u converts to long */
  long l = -1;
  printf("%d\n", l < u);
  unsigned char a = 250, b = 5;
  printf("%d\n", a + b > 200);
  printf("%d\n", a < b + 250);
  printf("%d\n", -1 <= (unsigned)1);
  printf("%d\n", 1u - 2u > 0);
  printf("%d\n", 3 > 2 == 1);
  return 0;
}
