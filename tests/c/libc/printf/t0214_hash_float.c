/* # flag with e, g, a conversions (values verified against glibc) */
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
  r = snprintf(b, sizeof b, "%#e", 1.5);
  if (!eq(b, "1.500000e+00")) return 1;
  r = snprintf(b, sizeof b, "%#.0e", 1.5);
  if (!eq(b, "2.e+00")) return 2;
  r = snprintf(b, sizeof b, "%#g", 1.0);
  if (!eq(b, "1.00000")) return 3;
  r = snprintf(b, sizeof b, "%#g", 100000.0);
  if (!eq(b, "100000.")) return 4;
  r = snprintf(b, sizeof b, "%#a", 1.0);
  if (!eq(b, "0x1.p+0")) return 5;
  r = snprintf(b, sizeof b, "%#.0a", 1.0);
  if (!eq(b, "0x1.p+0")) return 6;
  r = snprintf(b, sizeof b, "%#.0f", 2.5);
  if (!eq(b, "2.")) return 7;
  r = snprintf(b, sizeof b, "%#.0g", 2.5);
  if (!eq(b, "2.")) return 8;
  return 0;
}
