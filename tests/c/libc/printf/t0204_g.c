/* %g and %G conversions (values verified against glibc) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[256];
  int r;
  r = snprintf(b, sizeof b, "%g %g", 100000.0, 1000000.0);
  if (!eq(b, "100000 1e+06")) return 1;
  r = snprintf(b, sizeof b, "%g %g", 0.0001, 1e-5);
  if (!eq(b, "0.0001 1e-05")) return 2;
  r = snprintf(b, sizeof b, "%g %g", 0.5, 123456.0);
  if (!eq(b, "0.5 123456")) return 3;
  r = snprintf(b, sizeof b, "%g", 1234567.0);
  if (!eq(b, "1.23457e+06")) return 4;
  r = snprintf(b, sizeof b, "%g %g", 0.0, -0.0);
  if (b[0] != '0' || b[2] != '-') return 5;
  r = snprintf(b, sizeof b, "%#g", 1.5);
  if (!eq(b, "1.50000")) return 6;
  r = snprintf(b, sizeof b, "%.3g", 123456.0);
  if (!eq(b, "1.23e+05")) return 7;
  r = snprintf(b, sizeof b, "%g", 1e-320);
  if (!eq(b, "9.99989e-321")) return 8;
  r = snprintf(b, sizeof b, "%g", 5e-324);
  if (!eq(b, "4.94066e-324")) return 9;
  r = snprintf(b, sizeof b, "%G", 1e-5);
  if (!eq(b, "1E-05")) return 10;
  return 0;
}
