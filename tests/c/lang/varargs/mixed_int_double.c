// FEATURES: lang.func.varargs lang.type.float-conv
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>

/* reads n (int, double) pairs; prints int sum and 4x double sum */
static void mix(int n, ...) {
  va_list ap;
  int si = 0;
  double sd = 0.0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    int iv = va_arg(ap, int);
    double dv = va_arg(ap, double);
    si += iv;
    sd += dv;
  }
  va_end(ap);
  printf("%d %d\n", si, (int)(sd * 4.0));
}

int main(void) {
  mix(2, 1, 0.5, 2, 1.25);              /* si=3, sd=1.75 -> 7 */
  mix(3, 10, 2.5, 20, 0.25, 30, 1.0);   /* si=60, sd=3.75 -> 15 */
  return 0;
}
