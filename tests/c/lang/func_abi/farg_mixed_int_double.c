// FEATURES: lang.func.float-args lang.func.many-args lang.type.double-arith
// ORACLE: any
#include <stdio.h>
static double mix68(int a, int b, int c, int d, int e, int f,
                    double u, double v, double w, double x, double y, double z, double p, double q) {
  return (a + b + c + d + e + f) + (u + v + w + x + y + z + p + q);
}
int main(void) {
  double r1 = mix68(1, 2, 3, 4, 5, 6, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5);
  double r2 = mix68(-1, -2, -3, -4, -5, -6, -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5);
  printf("%d %d %d %d\n", (int)r1, r1 == 61.0, (int)r2, r2 == -61.0);
  return 0;
}
