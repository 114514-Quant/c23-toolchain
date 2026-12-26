// FEATURES: lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 42;
  printf("%d\n", -x);
  printf("%d\n", +x);
  printf("%d\n", - -x);
  printf("%d\n", -x + 1);
  unsigned u = 5;
  printf("%u\n", -u);
  return 0;
}
