// FEATURES: libc.stdarg.va_arg libc.stdarg.va_start lang.type.double-arith
// MODE: run
#include <stdarg.h>

/* 10 double arguments: 8 fit in the SSE register save area, 2 come from the
   overflow area. */
static double dsum(int n, ...) {
  va_list ap;
  double total = 0.0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) total += va_arg(ap, double);
  va_end(ap);
  return total;
}

int main(void) {
  double r = dsum(10, 0.5, 0.25, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0, 64.0, 128.0);
  if (r != 255.75) return 1;
  if (dsum(1, 0.5) != 0.5) return 2;
  if (dsum(2, 0.5, 0.5) != 1.0) return 3;
  if (dsum(0) != 0.0) return 4;
  return 0;
}
