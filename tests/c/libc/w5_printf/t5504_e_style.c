/* C23 7.23.6.1: %e exponent form and rounding */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>
int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%.2e", 123456.0);
  if (r != 8) return 1;
  r = snprintf(b, sizeof b, "%.0e", 1.5);
  if (r != 5) return 2;
  r = snprintf(b, sizeof b, "%.0e", 2.5);
  if (r != 5) return 3;
  r = snprintf(b, sizeof b, "%.0e", 3.5);
  if (r != 5) return 4;
  r = snprintf(b, sizeof b, "%.0e", 0.5);
  if (r != 5) return 5;
  r = snprintf(b, sizeof b, "%.2e", 999999.0);
  if (r != 8) return 6;
  r = snprintf(b, sizeof b, "%.1e", 9.99);
  if (r != 7) return 7;
  r = snprintf(b, sizeof b, "%.0e", 9.5);
  if (r != 5) return 8;
  r = snprintf(b, sizeof b, "%.0e", 8.5);
  if (r != 5) return 9;
  r = snprintf(b, sizeof b, "%E", 12345.6789);
  if (r != 12) return 10;
  r = snprintf(b, sizeof b, "%.3e", 0.000123456);
  if (r != 9) return 11;
  r = snprintf(b, sizeof b, "%e", 0.0);
  if (r != 12) return 12;
  return 0;
}
