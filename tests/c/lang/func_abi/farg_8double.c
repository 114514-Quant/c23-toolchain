// FEATURES: lang.func.float-args lang.type.double-arith lang.expr.call
// ORACLE: any
#include <stdio.h>
static double dsum8(double a, double b, double c, double d,
                    double e, double f, double g, double h) {
  return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8;
}
int main(void) {
  double r1 = dsum8(1, 2, 3, 4, 5, 6, 7, 8);
  double r2 = dsum8(0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5);
  printf("%d %d %d %d\n", (int)r1, r1 == 204.0, (int)r2, r2 == 186.0);
  return 0;
}
