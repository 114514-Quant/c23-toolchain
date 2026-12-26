// FEATURES: lang.type.float-arith lang.func.varargs
// MODE: run
#include <stdio.h>
#include <stdarg.h>

static double dsum(int n, ...) {
  va_list ap;
  double s = 0.0;
  va_start(ap, n);
  for (int i = 0; i < n; i++)
    s += va_arg(ap, double);
  va_end(ap);
  return s;
}

int main(void) {
  /* 8 doubles: exactly fills the 8 SSE registers */
  printf("%d\n", (int)dsum(8, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0));
  /* 9 doubles: one must spill to the stack */
  printf("%d\n", (int)(dsum(9, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5) * 2.0));
  return 0;
}
