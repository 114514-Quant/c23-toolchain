/* C23 7.21.6.1: %f rounding, half-to-even at the requested digit */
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
  r = snprintf(b, sizeof b, "%.0f", 0.5);
  if (!eq(b, "0")) return 1;
  r = snprintf(b, sizeof b, "%.0f", 1.5);
  if (!eq(b, "2")) return 2;
  r = snprintf(b, sizeof b, "%.0f", 2.5);
  if (!eq(b, "2")) return 3;
  r = snprintf(b, sizeof b, "%.0f", 3.5);
  if (!eq(b, "4")) return 4;
  r = snprintf(b, sizeof b, "%.0f", 4.5);
  if (!eq(b, "4")) return 5;
  r = snprintf(b, sizeof b, "%.0f", -0.5);
  if (!eq(b, "-0")) return 6;
  r = snprintf(b, sizeof b, "%.0f", -1.5);
  if (!eq(b, "-2")) return 7;
  r = snprintf(b, sizeof b, "%.0f", -2.5);
  if (!eq(b, "-2")) return 8;
  r = snprintf(b, sizeof b, "%.0f", 25.5);
  if (!eq(b, "26")) return 9;
  r = snprintf(b, sizeof b, "%.0f", 24.5);
  if (!eq(b, "24")) return 10;
  r = snprintf(b, sizeof b, "%#.0f", 1.5);
  if (!eq(b, "2.")) return 11;
  r = snprintf(b, sizeof b, "%.0f", 0.0);
  if (!eq(b, "0")) return 12;
  return 0;
}
