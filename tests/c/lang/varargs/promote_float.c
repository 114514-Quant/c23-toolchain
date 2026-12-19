// FEATURES: lang.func.varargs lang.type.promotion lang.func.float-args
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* float arguments are promoted to double; read back as double */
static double fsum(int n, ...) {
  va_list ap;
  double s = 0.0;
  va_start(ap, n);
  for (int i = 0; i < n; i++)
    s += va_arg(ap, double);
  va_end(ap);
  return s;
}

int main(void) {
  float a = 1.5f, b = 2.25f;
  /* 1.5 + 2.25 + 3.0 = 6.75 */
  printf("%d\n", (int)(fsum(3, a, b, 3.0) * 4.0));
  printf("%d\n", (int)(fsum(2, a, a) * 4.0));
  return 0;
}
