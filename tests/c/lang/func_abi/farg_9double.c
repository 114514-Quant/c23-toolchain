// FEATURES: lang.func.float-args lang.func.many-args lang.type.double-arith
// ORACLE: any
#include <stdio.h>
static double dsum9(double a1, double a2, double a3, double a4, double a5,
                     double a6, double a7, double a8, double a9) {
  return a1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 + a7 * 7 + a8 * 8 + a9 * 9;
}
int main(void) {
  double r1 = dsum9(1, 2, 3, 4, 5, 6, 7, 8, 9);
  double r2 = dsum9(9, 8, 7, 6, 5, 4, 3, 2, 1);
  printf("%d %d %d %d\n", (int)r1, r1 == 285.0, (int)r2, r2 == 165.0);
  return 0;
}
