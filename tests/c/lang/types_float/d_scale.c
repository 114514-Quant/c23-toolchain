// FEATURES: lang.type.double-arith
// MODE: run
// printing double values through integer scaling (no floating printf conversions)
#include <stdio.h>

int main(void) {
  double x = 0.5;
  printf("%lld\n", (long long)(x * 100));
  double y = 1.0 / 3.0;
  printf("%lld\n", (long long)(y * 1e9));
  double z = 2.0 / 3.0;
  printf("%lld\n", (long long)(z * 1e9));
  double w = 0.1 + 0.2;
  printf("%d\n", (int)(w == 0.3));
  printf("%d\n", (int)(w > 0.3));
  printf("%lld\n", (long long)(w * 1e10));
  double v = 0.5 + 0.25;
  printf("%lld\n", (long long)(v * 1e9));
  double t = 1.0 / 7.0;
  printf("%lld\n", (long long)(t * 1e9));
  double s = 123456.789;
  printf("%lld\n", (long long)(s * 1000));
  return 0;
}
