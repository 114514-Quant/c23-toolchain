/* C23 7.23.6.1: %g style selection and # flag */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>
int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%.3g", 12345.0);
  if (r != 8) return 1;
  r = snprintf(b, sizeof b, "%.8g", 123456789.0);
  if (r != 13) return 2;
  r = snprintf(b, sizeof b, "%#g", 100.0);
  if (r != 7) return 3;
  r = snprintf(b, sizeof b, "%#.10g", 1.0);
  if (r != 11) return 4;
  r = snprintf(b, sizeof b, "%.2g", 9.99);
  if (r != 2) return 5;
  r = snprintf(b, sizeof b, "%.2g", 99.9);
  if (r != 5) return 6;
  r = snprintf(b, sizeof b, "%.3g", 0.0009999);
  if (r != 5) return 7;
  r = snprintf(b, sizeof b, "%g", 0.0001);
  if (r != 6) return 8;
  r = snprintf(b, sizeof b, "%g", 123456.0);
  if (r != 6) return 9;
  r = snprintf(b, sizeof b, "%g", 1234567.0);
  if (r != 11) return 10;
  r = snprintf(b, sizeof b, "%g", 0.0);
  if (r != 1) return 11;
  r = snprintf(b, sizeof b, "%G", 1.5e20);
  if (r != 7) return 7;
  r = snprintf(b, sizeof b, "%g", -123.456);
  if (r != 8) return 13;
  return 0;
}
