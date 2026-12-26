// FEATURES: lang.expr.conditional
// ORACLE: any
/* ?: is right-associative: a ? b : c ? d : e parses as a ? b : (c ? d : e) */
#include <stdio.h>
int main(void) {
  int a = 1, b = 0;
  printf("%d\n", a ? (b ? 1 : 2) : 3);
  printf("%d\n", a ? b ? 1 : 2 : 3);
  printf("%d\n", 0 ? 1 : 0 ? 2 : 3);
  printf("%d\n", 0 ? 1 : 1 ? 2 : 3);
  return 0;
}
