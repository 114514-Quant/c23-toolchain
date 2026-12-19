/* printf directly to stdout: floating conversions (expected output in .expected) */
// FEATURES: libc.stdio.printf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  printf("%.3f|%.1f|%.0f\n", 1.5, 0.25, 2.5);
  printf("%e|%E\n", 123456.0, 123456.0);
  printf("%g|%g|%g\n", 100000.0, 1000000.0, 0.0001);
  printf("%a|%a\n", 0.5, 1.5);
  printf("%Lf|%La\n", 1.5L, 1.5L);
  printf("%f|%e|%g|%a\n", 1.0 / 0.0, 1.0 / 0.0, 1.0 / 0.0, 1.0 / 0.0);
  printf("%f\n", __builtin_nan(""));
  return 0;
}
