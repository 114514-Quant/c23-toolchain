// FEATURES: lang.decl.enum lang.expr.bitwise
// ORACLE: any
#include <stdio.h>

enum Flag { F1 = 1, F2 = 2, F4 = 4, F8 = 8 };

int main(void) {
  unsigned mask = F1 | F4;
  printf("%u\n", mask);
  mask |= F8;
  printf("%u\n", mask);
  printf("%d %d\n", (mask & F2) != 0, (mask & F4) != 0);
  return 0;
}
