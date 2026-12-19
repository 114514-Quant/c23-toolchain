/* %g exponent-boundary selection and precision (values verified against glibc) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  char b[512];
  int r;
  r = snprintf(b, sizeof b, "%g %g", 999999.0, 1000001.0);
  if (b[0] != '9' || b[1] != '9' || b[2] != '9') return 1;
  r = 0;
  r = snprintf(b, sizeof b, "%g", 1e6);
  if (b[0] != '1' || b[1] != 'e' || b[2] != '+') return 2;
  r = snprintf(b, sizeof b, "%g", 1e-4);
  if (b[0] != '0' || b[1] != '.') return 3;
  r = snprintf(b, sizeof b, "%g", 1e-5);
  if (b[0] != '1' || b[1] != 'e' || b[2] != '-') return 4;
  r = snprintf(b, sizeof b, "%g", 0.0);
  if (b[0] != '0' || b[1] != 0) return 5;
  r = snprintf(b, sizeof b, "%#g", 0.0);
  if (b[0] != '0' || b[1] != '.') return 6;
  r = snprintf(b, sizeof b, "%.0g", 123456.0);
  if (b[0] != '1' || b[1] != 'e' || b[2] != '+') return 7;
  r = snprintf(b, sizeof b, "%.0g", 2.5);
  if (b[0] != '2' || b[1] != 0) return 8;
  r = snprintf(b, sizeof b, "%.0e", 1.5);
  if (b[0] != '2' || b[1] != 'e' || b[2] != '+') return 9;
  r = snprintf(b, sizeof b, "%.0e", 0.0);
  if (b[0] != '0' || b[1] != 'e' || b[2] != '+') return 10;
  return 0;
}
