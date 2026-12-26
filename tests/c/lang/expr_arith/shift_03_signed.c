// FEATURES: lang.expr.shift
// ORACLE: right shift of non-negative values; unsigned shifts
#include <stdio.h>
int main(void) {
  int v = 1 << 20;
  printf("%d\n", v >> 4);
  printf("%d\n", v >> 19);
  printf("%d\n", v >> 20);
  printf("%d\n", v >> 21);
  unsigned u = 1u << 31;
  printf("%u\n", u >> 31);
  printf("%u\n", u >> 30);
  return 0;
}
