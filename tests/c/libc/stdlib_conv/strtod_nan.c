// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  double d;
  s = "nan";
  d = strtod(s, &e);
  if (d == d || e != s + 3) return 1;
  s = "NAN";
  d = strtod(s, &e);
  if (d == d || e != s + 3) return 2;
  s = "nan(1)";
  d = strtod(s, &e);
  if (d == d || e != s + 6) return 3;
  s = "nan(123)";
  d = strtod(s, &e);
  if (d == d || e != s + 8) return 4;
  s = "nan(";
  d = strtod(s, &e);
  if (d == d || e != s + 3) return 5;
  s = "-NaN";
  d = strtod(s, &e);
  if (d == d || e != s + 4) return 6;
  s = "+nan";
  d = strtod(s, &e);
  if (d == d || e != s + 4) return 7;
  return 0;
}
