// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  double d = 0.0;
  float f = 0.0f;
  /* simple decimals */
  if (sscanf("0.5", "%lf", &d) != 1 || d != 0.5) return 1;
  if (sscanf("-2.5", "%lf", &d) != 1 || d != -2.5) return 2;
  /* exponent forms */
  if (sscanf("1e3", "%lf", &d) != 1 || d != 1000.0) return 3;
  if (sscanf("2.5e-2", "%lf", &d) != 1 || d != 0.025) return 4;
  if (sscanf("1E3", "%lf", &d) != 1 || d != 1000.0) return 5;
  /* hex floating */
  if (sscanf("0x1.8p3", "%lf", &d) != 1 || d != 12.0) return 6;
  if (sscanf("0x1p-1", "%lf", &d) != 1 || d != 0.5) return 7;
  /* %f into float */
  if (sscanf("1.25", "%f", &f) != 1 || f != 1.25f) return 8;
  /* forms without integer part or without fraction part */
  if (sscanf(".5", "%lf", &d) != 1 || d != 0.5) return 9;
  if (sscanf("5.", "%lf", &d) != 1 || d != 5.0) return 10;
  /* maximal parse: trailing 'e' with no exponent is not consumed */
  if (sscanf("1e", "%lf", &d) != 1 || d != 1.0) return 11;
  /* infinity */
  if (sscanf("inf", "%lf", &d) != 1 || d <= 1e308) return 12;
  if (sscanf("-INFINITY", "%lf", &d) != 1 || d >= -1e308) return 13;
  /* NaN */
  if (sscanf("nan", "%lf", &d) != 1 || d == d) return 14;
  return 0;
}
