// FEATURES: libc.stdarg.va_arg libc.stdarg.va_start lang.func.float-args lang.func.varargs
// MODE: run
#include <stdarg.h>

/* Mixed integer/double/pointer arguments exercise both the GP and SSE register
   save areas of the System V AMD64 va_list. */
static double vmix(int n, ...) {
  va_list ap;
  double total = 0.0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    int kind = va_arg(ap, int);
    if (kind == 0) total += (double)va_arg(ap, int);
    else if (kind == 1) total += va_arg(ap, double);
    else total += (double)(long)va_arg(ap, void *);
  }
  va_end(ap);
  return total;
}

int main(void) {
  static char obj;
  if (vmix(3, 0, 5, 1, 2.5, 2, &obj) != 5.0 + 2.5 + (double)(long)&obj) return 1;
  if (vmix(2, 1, 0.5, 1, 0.25) != 0.75) return 2;
  if (vmix(1, 0, 42) != 42.0) return 3;
  if (vmix(0) != 0.0) return 4;
  return 0;
}
