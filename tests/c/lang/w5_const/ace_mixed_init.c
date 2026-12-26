// FEATURES: lang.expr.const-expr lang.type.float-arith
// Arithmetic constant expressions with floating arithmetic in initializers (C23 6.6p4-5)
#include <stdio.h>
double d1 = 1.5 * 2.0;
double d2 = 2.0 / 4.0;
double d3 = 0.5 + 0.25;
float f1 = 1.5f + 2.5f;
double d4 = 3 * 2 + 0.5;
int main(void) {
  printf("%d %d %d %d %d\n",
         (int)d1, (int)(d2 * 10), (int)(d3 * 4), (int)f1, (int)(d4 * 10));
  return 0;
}
