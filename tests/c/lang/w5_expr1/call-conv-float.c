// FEATURES: lang.func.prototype-conv
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
double dsum(int n, ...) {
  va_list ap;
  double s = 0.0;
  int i;
  va_start(ap, n);
  for (i = 0; i < n; i++) s += va_arg(ap, double);
  va_end(ap);
  return s;
}
int main(void) {
  /* float undergoes the default argument promotion to double */
  float f = 1.5f;
  double d = 2.25;
  double r = dsum(3, f, d, 0.25);
  printf("%d %d\n", (int)r, r == 4.0);
  return 0;
}
