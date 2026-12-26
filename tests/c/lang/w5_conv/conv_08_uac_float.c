// FEATURES: lang.type.uac lang.type.float-arith
// MODE: run
// ORACLE: any
// 6.3.1.8: if one operand is real floating, the other converts to its type
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)_Generic(1.5f + 2, float: 1, double: 2, default: 0));
  printf("%d\n", (int)_Generic(1.5f + 2.0, double: 1, float: 2, default: 0));
  printf("%d\n", (int)_Generic(2 + 1.5, double: 1, float: 2, default: 0));
  printf("%d\n", (int)_Generic(1.5f + 2.0L, long double: 1, double: 2, default: 0));
  printf("%d\n", (int)(1.5f + 2 == 3.5f));
  printf("%d\n", (int)(7 / 2.0 == 3.5));
  return 0;
}
