// FEATURES: lang.type.uac lang.expr.relational
// MODE: run
// ORACLE: any
// 6.3.1.8: comparisons use the usual arithmetic conversions
#include <stdio.h>
int main(void) {
  int i = -1;
  unsigned u = 1u;
  long l = -1;
  printf("%d\n", i < u);
  printf("%d\n", l < u);
  printf("%d\n", 1u == 1);
  printf("%d\n", 4294967295u == -1);
  printf("%d\n", 0u > -1);
  return 0;
}
