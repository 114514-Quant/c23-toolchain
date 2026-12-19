/* %e and %E conversions (values verified against glibc) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] && b[i]; i++)
    if (a[i] != b[i])
      return 0;
  return a[i] == b[i];
}

int main(void) {
  char b[256];
  int r;
  r = snprintf(b, sizeof b, "%e", 0.0);
  if (!eq(b, "0.000000e+00")) return 1;
  r = snprintf(b, sizeof b, "%e", 123456.0);
  if (!eq(b, "1.234560e+05")) return 2;
  r = snprintf(b, sizeof b, "%e", 1e100);
  if (!eq(b, "1.000000e+100")) return 3;
  r = snprintf(b, sizeof b, "%E", 1e100);
  if (!eq(b, "1.000000E+100")) return 4;
  r = snprintf(b, sizeof b, "%.2e", 1234.5678);
  if (!eq(b, "1.23e+03")) return 5;
  r = snprintf(b, sizeof b, "%e", 5e-324);
  if (!eq(b, "4.940656e-324")) return 6;
  r = snprintf(b, sizeof b, "%E", 5e-324);
  if (!eq(b, "4.940656E-324")) return 7;
  r = snprintf(b, sizeof b, "%e", 1e-5);
  if (!eq(b, "1.000000e-05")) return 8;
  r = snprintf(b, sizeof b, "%20.3e|", 1234.5678);
  if (r != 21 || b[0] != ' ' || b[11] != '1' || b[12] != '.' || b[13] != '2' || b[14] != '3' || b[20] != '|') return 9;
  r = snprintf(b, sizeof b, "%e", 9.999999e-5);
  if (!eq(b, "9.999999e-05")) return 10;
  return 0;
}
