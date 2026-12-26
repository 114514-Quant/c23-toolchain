// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stddef.h>
#include <stdlib.h>
#include <math.h>
int main(void) {
  const char *s;
  char *e;
  double d;
  s = "inf";
  d = strtod(s, &e);
  if (!isinf(d) || d < 0 || e != s + 3) return 1;
  s = "INFINITY";
  d = strtod(s, &e);
  if (!isinf(d) || e != s + 8) return 2;
  s = "InF";
  d = strtod(s, &e);
  if (!isinf(d) || e != s + 3) return 3;
  s = "-inf";
  d = strtod(s, &e);
  if (!isinf(d) || d > 0 || e != s + 4) return 4;
  s = "nan";
  d = strtod(s, &e);
  if (!isnan(d) || e != s + 3) return 5;
  s = "NAN(0x123)";
  d = strtod(s, &e);
  if (!isnan(d) || e != s + 10) return 6;
  s = "nan()xyz";
  d = strtod(s, &e);
  if (!isnan(d) || e != s + 5) return 7;
  s = "-nan";
  d = strtod(s, &e);
  if (!isnan(d) || !signbit(d)) return 8;
  s = "+nan";
  d = strtod(s, &e);
  if (!isnan(d) || signbit(d)) return 9;
  s = "in";
  d = strtod(s, &e);
  if (d != 0.0 || e != s) return 10;
  s = "na";
  d = strtod(s, &e);
  if (d != 0.0 || e != s) return 11;
  return 0;
}
