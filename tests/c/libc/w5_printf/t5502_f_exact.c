/* C23 7.21.6.1: %f rounding of exactly representable binary fractions */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0)
      return 1;
  return 0;
}

int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%.2f", 0.125);
  if (!eq(b, "0.12")) return 1;
  r = snprintf(b, sizeof b, "%.2f", 0.375);
  if (!eq(b, "0.38")) return 2;
  r = snprintf(b, sizeof b, "%.2f", 0.875);
  if (!eq(b, "0.88")) return 3;
  r = snprintf(b, sizeof b, "%.1f", 0.25);
  if (!eq(b, "0.2")) return 4;
  r = snprintf(b, sizeof b, "%.1f", 0.75);
  if (!eq(b, "0.8")) return 5;
  r = snprintf(b, sizeof b, "%.1f", 2.25);
  if (!eq(b, "2.2")) return 6;
  r = snprintf(b, sizeof b, "%.1f", 2.75);
  if (!eq(b, "2.8")) return 7;
  r = snprintf(b, sizeof b, "%.3f", 0.4375);
  if (!eq(b, "0.438")) return 8;
  r = snprintf(b, sizeof b, "%.3f", 2.0625);
  if (!eq(b, "2.062")) return 9;
  r = snprintf(b, sizeof b, "%.4f", 0.0625);
  if (!eq(b, "0.0625")) return 10;
  return 0;
}
