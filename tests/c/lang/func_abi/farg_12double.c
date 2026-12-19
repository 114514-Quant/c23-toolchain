// FEATURES: lang.func.float-args lang.func.many-args lang.type.double-arith
// ORACLE: any
#include <stdio.h>
static double dsum12(double a1, double a2, double a3, double a4, double a5, double a6,
                      double a7, double a8, double a9, double a10, double a11, double a12) {
  return a1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 + a7 * 7 + a8 * 8 +
         a9 * 9 + a10 * 10 + a11 * 11 + a12 * 12;
}
int main(void) {
  double r1 = dsum12(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
  double r2 = dsum12(12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1);
  printf("%d %d %d %d\n", (int)r1, r1 == 650.0, (int)r2, r2 == 364.0);
  return 0;
}
