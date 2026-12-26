/* subnormals and extreme magnitudes (values verified against glibc) */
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
  char b[512];
  int r;
  r = snprintf(b, sizeof b, "%f", 5e-324);
  if (!eq(b, "0.000000")) return 1;
  r = snprintf(b, sizeof b, "%e", 5e-324);
  if (!eq(b, "4.940656e-324")) return 2;
  r = snprintf(b, sizeof b, "%g", 5e-324);
  if (!eq(b, "4.94066e-324")) return 3;
  r = snprintf(b, sizeof b, "%a", 5e-324);
  if (!eq(b, "0x0.0000000000001p-1022")) return 4;
  r = snprintf(b, sizeof b, "%a", 1e-310);
  if (!eq(b, "0x0.012688b70e62bp-1022")) return 5;
  r = snprintf(b, sizeof b, "%e", 2.2250738585072014e-308);
  if (!eq(b, "2.225074e-308")) return 6;
  r = snprintf(b, sizeof b, "%a", 2.2250738585072014e-308);
  if (!eq(b, "0x1p-1022")) return 7;
  r = snprintf(b, sizeof b, "%f", 1e16);
  if (!eq(b, "10000000000000000.000000")) return 8;
  r = snprintf(b, sizeof b, "%g", 1e17);
  if (!eq(b, "1e+17")) return 9;
  r = snprintf(b, sizeof b, "%.20f", 0.1);
  if (!eq(b, "0.10000000000000000555")) return 10;
  r = snprintf(b, sizeof b, "%.17g", 0.1);
  if (!eq(b, "0.10000000000000001")) return 11;
  r = snprintf(b, sizeof b, "%.15g", 0.1);
  if (!eq(b, "0.1")) return 12;
  r = snprintf(b, sizeof b, "%f", 123456789.123456789);
  if (!eq(b, "123456789.123457")) return 13;
  return 0;
}
