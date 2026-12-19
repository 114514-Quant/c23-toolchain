// FEATURES: lang.func.float-args lang.func.many-args lang.type.double-arith
// ORACLE: any
#include <stdio.h>
static double interleave(int a, double b, int c, double d, int e, double f,
                          int g, double h, int i, double j, int k, double l) {
  return a + b + c + d + e + f + g + h + i + j + k + l;
}
int main(void) {
  double r1 = interleave(1, 0.5, 2, 0.5, 3, 0.5, 4, 0.5, 5, 0.5, 6, 0.5);
  double r2 = interleave(-6, -0.5, -5, -0.5, -4, -0.5, -3, -0.5, -2, -0.5, -1, -0.5);
  printf("%d %d %d %d\n", (int)r1, r1 == 24.0, (int)r2, r2 == -24.0);
  return 0;
}
