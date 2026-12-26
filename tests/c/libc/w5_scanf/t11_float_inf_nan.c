// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: inf / nan subject sequences (strtod style) */
#include <math.h>
#include <stdio.h>
int main(void) {
  double d = 0.0;
  if (sscanf("inf", "%lf", &d) != 1 || !isinf(d) || d < 0) return 1;
  if (sscanf("INFINITY", "%lf", &d) != 1 || !isinf(d) || d < 0) return 2;
  if (sscanf("infinity", "%lf", &d) != 1 || !isinf(d) || d < 0) return 3;
  if (sscanf("Inf", "%lf", &d) != 1 || !isinf(d) || d < 0) return 4;
  if (sscanf("-inf", "%lf", &d) != 1 || !isinf(d) || d > 0) return 5;
  if (sscanf("nan", "%lf", &d) != 1 || !isnan(d)) return 6;
  if (sscanf("NAN", "%lf", &d) != 1 || !isnan(d)) return 7;
  if (sscanf("nan(1)", "%lf", &d) != 1 || !isnan(d)) return 8;
  if (sscanf("-nan", "%lf", &d) != 1 || !isnan(d)) return 9;
  return 0;
}
