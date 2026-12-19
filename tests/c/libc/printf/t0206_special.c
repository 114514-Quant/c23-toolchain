/* inf/nan across all float conversions (values verified against glibc) */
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
  double inf = 1.0 / 0.0;
  double ninf = -1.0 / 0.0;
  double nan = __builtin_nan("");
  r = snprintf(b, sizeof b, "%f %F %e %E %g %G %a %A", inf, inf, inf, inf, inf, inf, inf, inf);
  if (!eq(b, "inf INF inf INF inf INF inf INF")) return 1;
  r = snprintf(b, sizeof b, "%f", ninf);
  if (!eq(b, "-inf")) return 2;
  r = snprintf(b, sizeof b, "%e %g %a", ninf, ninf, ninf);
  if (!eq(b, "-inf -inf -inf")) return 3;
  r = snprintf(b, sizeof b, "%E %G", ninf, ninf);
  if (!eq(b, "-INF -INF")) return 4;
  r = snprintf(b, sizeof b, "%f %F %e %E %g %G %a %A", nan, nan, nan, nan, nan, nan, nan, nan);
  if (!eq(b, "nan NAN nan NAN nan NAN nan NAN")) return 5;
  r = snprintf(b, sizeof b, "%+f % f", inf, inf);
  if (!eq(b, "+inf  inf")) return 6;
  r = snprintf(b, sizeof b, "%+e %+g", inf, inf);
  if (!eq(b, "+inf +inf")) return 7;
  r = snprintf(b, sizeof b, "%+f % f", nan, nan);
  if (!eq(b, "+nan  nan")) return 8;
  return 0;
}
