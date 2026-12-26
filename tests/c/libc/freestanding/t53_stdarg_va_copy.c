// FEATURES: libc.stdarg.va_copy lang.func.va-copy libc.stdarg.va_arg
// MODE: run
#include <stdarg.h>

/* Sum the arguments twice using va_copy, and once through a helper that takes
   the va_list by pointer. */
static int sum_once(va_list *app, int n) {
  int total = 0;
  for (int i = 0; i < n; i++) total += va_arg(*app, int);
  return total;
}

static int sum_twice(int n, ...) {
  va_list ap, cp;
  va_start(ap, n);
  va_copy(cp, ap);
  int a = sum_once(&ap, n);
  va_end(ap);
  int b = 0;
  for (int i = 0; i < n; i++) b += va_arg(cp, int);
  va_end(cp);
  return a == b ? a : -1;
}

int main(void) {
  if (sum_twice(3, 1, 2, 3) != 6) return 1;
  if (sum_twice(5, 10, 20, 30, 40, 50) != 150) return 2;
  if (sum_twice(0) != 0) return 3;
  if (sum_twice(9, 1, 1, 1, 1, 1, 1, 1, 1, 1) != 9) return 4;
  return 0;
}
