// FEATURES: lang.func.varargs lang.func.float-args
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* 12 doubles: 1 named + 11 variadic; 7 in XMM registers, 4 on the stack */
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
  printf("%d\n", (int)dsum(11, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0));
  printf("%d\n", (int)dsum(3, 1.5, 2.5, 6.0));
  return 0;
}
