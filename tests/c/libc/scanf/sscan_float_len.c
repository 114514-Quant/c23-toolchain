// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  double d = 0.0;
  long double ld = 0.0L;
  float f = 0.0f;
  /* %f into float, %lf into double, %Lf into long double */
  if (sscanf("1.5", "%f", &f) != 1 || f != 1.5f) return 1;
  if (sscanf("2.5", "%lf", &d) != 1 || d != 2.5) return 2;
  if (sscanf("3.5", "%Lf", &ld) != 1 || ld != 3.5L) return 3;
  /* %e and %g accept the same syntax as %f */
  if (sscanf("1.5e2", "%le", &d) != 1 || d != 150.0) return 4;
  if (sscanf("0.25", "%lg", &d) != 1 || d != 0.25) return 5;
  /* %a accepts hex floating input */
  if (sscanf("0x1.8p3", "%la", &d) != 1 || d != 12.0) return 6;
  /* width limits the characters used */
  if (sscanf("12.75", "%3lf", &d) != 1 || d != 12.0) return 7;
  if (sscanf("12.75", "%4lf", &d) != 1 || d != 12.7) return 8;
  return 0;
}
