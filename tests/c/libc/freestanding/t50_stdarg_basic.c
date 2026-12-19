// FEATURES: libc.stdarg.va_list libc.stdarg.va_start libc.stdarg.va_arg libc.stdarg.va_end lang.func.varargs
// MODE: run
#include <stdarg.h>

static int sum3(int a, int b, int c) { return a + b + c; }

static int vsum(int n, ...) {
  va_list ap;
  int total = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) total += va_arg(ap, int);
  va_end(ap);
  return total;
}

int main(void) {
  if (sum3(1, 2, 3) != 6) return 1;
  if (vsum(3, 10, 20, 30) != 60) return 2;
  if (vsum(1, 5) != 5) return 3;
  if (vsum(0) != 0) return 4;
  return 0;
}
