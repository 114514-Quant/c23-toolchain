// MODE: run
// FEATURES: lang.type.double-arith lang.func.float-args
// Many double values live across calls: spilled XMM values need distinct scratch
// slots and must reload with their exact bits.  Results are printed as integers
// because the test runtime's printf has no float conversions.
#include <stdio.h>
static double scale(double x, double k) { return x * k; }
static double bump(double x, double k) { return x + k; }
int main(void) {
  double d0 = 0.5, d1 = 1.25, d2 = -2.75, d3 = 3.125, d4 = 100.0, d5 = 0.0625;
  double r = scale(d0 + d1 + d2 + d3 + d4 + d5, 2.0);
  double s = d0 * d1 - d2 * d3 + d4 / d5;
  double t = bump(bump(bump(d0, d1), d2), d3) * d4;
  int ok = 1;
  ok &= r == 204.375;
  ok &= s == 1609.21875;
  ok &= t == 212.5;
  ok &= (d0 < d1) + (d2 < d3) + (d5 < d4) == 3;
  ok &= scale(d4, d5) == 6.25;
  printf("%d %d %d\n", ok, (int)(s * 1000), (int)(t * 10));
  return 0;
}
