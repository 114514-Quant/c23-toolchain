// FEATURES: lang.func.varargs lang.func.float-args
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* 20 doubles: 8 in XMM registers, 12 on the stack */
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
  printf("%d\n", (int)dsum(20, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
                           1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0));
  printf("%d\n", (int)dsum(12, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5));
  return 0;
}
