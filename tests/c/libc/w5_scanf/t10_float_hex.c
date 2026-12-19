// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: hexadecimal floating conversion (strtod style) */
#include <stdio.h>
int main(void) {
  double d = 0.0;
  if (sscanf("0x1.8p3", "%lf", &d) != 1 || d != 12.0) return 1;
  if (sscanf("0x1p-1", "%lf", &d) != 1 || d != 0.5) return 2;
  if (sscanf("0x1p4", "%lf", &d) != 1 || d != 16.0) return 3;
  if (sscanf("0x.8p1", "%lf", &d) != 1 || d != 1.0) return 4;
  if (sscanf("0X1P3", "%lf", &d) != 1 || d != 8.0) return 5;
  /* e is a hex digit here, not an exponent marker */
  if (sscanf("0x1e2", "%lf", &d) != 1 || d != 482.0) return 6;
  if (sscanf("0x1p10", "%lf", &d) != 1 || d != 1024.0) return 7;
  if (sscanf("0x1p-3", "%lf", &d) != 1 || d != 0.125) return 8;
  if (sscanf("0x1p+3", "%lf", &d) != 1 || d != 8.0) return 9;
  /* trailing junk after the exponent is not consumed */
  if (sscanf("0x8p1x", "%lf", &d) != 1 || d != 16.0) return 10;
  return 0;
}
