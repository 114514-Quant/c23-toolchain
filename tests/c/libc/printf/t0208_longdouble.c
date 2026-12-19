/* long double conversions with L modifier (values verified against glibc x87) */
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
  r = snprintf(b, sizeof b, "%Lf", 1.5L);
  if (!eq(b, "1.500000")) return 1;
  r = snprintf(b, sizeof b, "%Le", 1.5L);
  if (!eq(b, "1.500000e+00")) return 2;
  r = snprintf(b, sizeof b, "%Lg", 1.5L);
  if (!eq(b, "1.5")) return 3;
  r = snprintf(b, sizeof b, "%La", 1.5L);
  if (!eq(b, "0xcp-3")) return 4;
  r = snprintf(b, sizeof b, "%Lf", 0.1L);
  if (!eq(b, "0.100000")) return 5;
  r = snprintf(b, sizeof b, "%La", 0.1L);
  if (!eq(b, "0xc.ccccccccccccccdp-7")) return 6;
  r = snprintf(b, sizeof b, "%La", 2.0L);
  if (!eq(b, "0x8p-2")) return 7;
  r = snprintf(b, sizeof b, "%La", 16.0L);
  if (!eq(b, "0x8p+1")) return 8;
  r = snprintf(b, sizeof b, "%Lg", 1e-300L);
  if (!eq(b, "1e-300")) return 9;
  r = snprintf(b, sizeof b, "%La", 1e-300L);
  if (!eq(b, "0xa.b70fe17c79ac6cap-1000")) return 10;
  r = snprintf(b, sizeof b, "%Lf %Le %La", -0.0L, -0.0L, -0.0L);
  if (b[0] != '-' || b[1] != '0') return 11;
  r = snprintf(b, sizeof b, "%La", 0.0L);
  if (!eq(b, "0x0p+0")) return 12;
  r = snprintf(b, sizeof b, "%Lf", 100.0L);
  if (!eq(b, "100.000000")) return 13;
  return 0;
}
