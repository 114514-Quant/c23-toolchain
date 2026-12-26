// xtest-cplx-10: infinity and NaN stored in parts, classified through integer
// bit patterns and comparisons (no floating printf conversions).
// FEATURES: lang.decl.complex-declarator lang.expr.member lang.type.float-arith
#include <stdio.h>
#include <stdint.h>
union bits64 { double d; uint64_t u; };
static unsigned long long bits(double x) { union bits64 b; b.d = x; return b.u; }
static double from_bits(uint64_t u) { union bits64 b; b.u = u; return b.d; }
int main(void) {
  double inf = from_bits(0x7ff0000000000000ULL);
  double nan = from_bits(0x7ff8000000000000ULL);
  double _Complex z = 0.0;
  __real__ z = inf;
  printf("%d\n", bits(__real__ z) == 0x7ff0000000000000ULL);
  printf("%d\n", __real__ z > 1e308);
  double _Complex n = 0.0;
  __real__ n = nan;
  __imag__ n = 1.0;
  printf("%d\n", __real__ n != __real__ n);
  printf("%d\n", __real__ n == __real__ n);
  printf("%d\n", __real__ n < 1.0);
  printf("%d\n", __real__ n > 1.0);
  printf("%d\n", (bits(__real__ n) >> 52) == 0x7ff);
  double _Complex zi = 0.0;
  __real__ zi = 1.0;
  __imag__ zi = inf;
  double _Complex z1 = zi + 1.0;
  printf("%d %d\n", (int)__real__ z1, bits(__imag__ z1) == 0x7ff0000000000000ULL);
  double _Complex zi2 = 0.0;
  __real__ zi2 = inf;
  printf("%d\n", 1.0 / __real__ zi2 == 0.0);
  return 0;
}
