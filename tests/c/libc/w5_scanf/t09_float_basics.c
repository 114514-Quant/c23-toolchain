// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %f %e %g %a decimal floating conversion */
#include <stdio.h>
static int near(double a, double b) {
  double d = a - b;
  if (d < 0) d = -d;
  return d < 1e-9 * (b < 0 ? -b : b) + 1e-300;
}
int main(void) {
  double d = 0.0;
  float f = 0.0f;
  if (sscanf("0.5", "%lf", &d) != 1 || d != 0.5) return 1;
  if (sscanf("-2.5", "%lf", &d) != 1 || d != -2.5) return 2;
  if (sscanf("1e3", "%lf", &d) != 1 || d != 1000.0) return 3;
  if (sscanf("2.5e-1", "%lf", &d) != 1 || d != 0.25) return 4;
  if (sscanf(".5", "%lf", &d) != 1 || d != 0.5) return 5;
  if (sscanf("5.", "%lf", &d) != 1 || d != 5.0) return 6;
  if (sscanf("+3.25", "%lf", &d) != 1 || d != 3.25) return 7;
  if (sscanf("1.5e2", "%lf", &d) != 1 || d != 150.0) return 8;
  if (sscanf("1.5,2.5", "%lf,%f", &d, &f) != 2 || d != 1.5 || f != 2.5f) return 9;
  if (sscanf("1.25", "%f", &f) != 1 || f != 1.25f) return 10;
  if (sscanf("1E3", "%lf", &d) != 1 || d != 1000.0) return 11;
  if (sscanf("1e-3", "%lf", &d) != 1 || !near(d, 0.001)) return 12;
  if (sscanf("3.5e2", "%lf", &d) != 1 || d != 350.0) return 13;
  if (sscanf("-0.75", "%lf", &d) != 1 || d != -0.75) return 14;
  return 0;
}
