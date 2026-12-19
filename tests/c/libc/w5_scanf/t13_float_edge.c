// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: maximal-parse behaviour of floating conversions */
#include <stdio.h>
int main(void) {
  double d = 0.0;
  /* ("1e", "1e+", "0x": a prefix of a matching sequence that never completes. C23 7.23.6.2 EXAMPLE (\"100ergs\")
     makes these matching failures; implementations differ in practice, so they are not tested.) */
  /* trailing junk is left in the input */
  if (sscanf("1.5e3x", "%lf", &d) != 1 || d != 1500.0) return 4;
  if (sscanf("1..2", "%lf", &d) != 1 || d != 1.0) return 5;
  if (sscanf("1.5.5", "%lf", &d) != 1 || d != 1.5) return 6;
  /* no digits at all: matching failure */
  if (sscanf("e5", "%lf", &d) != 0) return 7;
  if (sscanf(".e1", "%lf", &d) != 0) return 8;
  if (sscanf("x", "%lf", &d) != 0) return 9;
  /* 'p' is not part of a decimal literal */
  if (sscanf("1p3", "%lf", &d) != 1 || d != 1.0) return 12;
  return 0;
}
