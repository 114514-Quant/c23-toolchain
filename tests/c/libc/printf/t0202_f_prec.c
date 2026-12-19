/* %f precision and # flag (values verified against glibc 2.31+ via oracle probes) */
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
  r = snprintf(b, sizeof b, "%.1f %.1f", 0.25, 0.75);
  if (!eq(b, "0.2 0.8")) return 1;
  r = 0;
  r = snprintf(b, sizeof b, "%.2f %.2f", 0.125, 0.375);
  if (!eq(b, "0.12 0.38")) return 2;
  r = snprintf(b, sizeof b, "%.2f %.2f", 0.625, 0.875);
  if (!eq(b, "0.62 0.88")) return 3;
  r = snprintf(b, sizeof b, "%.0f %.0f %.0f %.0f", 0.5, 1.5, 2.5, 3.5);
  if (!eq(b, "0 2 2 4")) return 4;
  r = snprintf(b, sizeof b, "%.0f %.0f", -0.5, -1.5);
  if (b[0] != '-' || b[1] != '0' || b[3] != '-' || b[4] != '2') return 5;
  r = snprintf(b, sizeof b, "%#.0f %#.0f", 1.0, 1.5);
  if (!eq(b, "1. 2.")) return 6;
  r = snprintf(b, sizeof b, "%#.0e", 1.5);
  if (!eq(b, "2.e+00")) return 7;
  r = snprintf(b, sizeof b, "%#g", 1.5);
  if (!eq(b, "1.50000")) return 8;
  r = snprintf(b, sizeof b, "%.3f", 2.5);
  if (!eq(b, "2.500")) return 9;
  r = snprintf(b, sizeof b, "%.6f", 123456.789);
  if (!eq(b, "123456.789000")) return 10;
  return 0;
}
