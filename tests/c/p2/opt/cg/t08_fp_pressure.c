// t08_fp_pressure: eight live double values plus live integers across a call with eight
// double arguments — xmm pressure forces spills while the integer state must survive.
#include <stdio.h>
// FEATURES: lang.type.float-arith lang.func.float-args lang.opt.o2 lang.type.double-arith
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
static volatile double g_d = 2.0;
static double mix8(double a, double b, double c, double d, double e, double f, double g, double h) {
  return a * 1.0 + b * 2.0 + c * 3.0 + d * 4.0 + e * 5.0 + f * 6.0 + g * 7.0 + h * 8.0;
}
int main(void) {
  double d0 = g_d, d1 = g_d * 2.0, d2 = g_d * 3.0, d3 = g_d * 4.0;
  double d4 = g_d * 0.5, d5 = g_d / 4.0, d6 = g_d + 1.5, d7 = g_d - 0.25;
  int i0 = 3, i1 = 5, i2 = 11;
  double r = d0 + d1 * d2 - d3 / d4 + d5 * d6 - d7;
  long keep = (long)(d0 * 10.0) + i0 * i1 + i2;
  double s = mix8(d0, d1, d2, d3, d4, d5, d6, d7);
  double u = (d0 * d1 + d2 * d3) / (d4 + d5) - s / 64.0;
  long acc = (long)(r * 100.0) + (long)(u * 100.0) + (long)(s * 64.0) + keep + i0 + i1 + i2;
  printf("%ld %ld %ld\n", (long)(r * 100.0), (long)(s * 64.0), acc);
  return 0;
}
