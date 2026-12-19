// FEATURES: lang.func.varargs lang.func.va-copy
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* two independent va_start/va_end cycles in one function */
static int two_passes(int n, ...) {
  va_list ap;
  int s = 0, i;
  va_start(ap, n);
  for (i = 0; i < n; i++)
    s += va_arg(ap, int);
  va_end(ap);
  va_start(ap, n);
  for (i = 0; i < n; i++)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

int main(void) {
  printf("%d\n", two_passes(3, 1, 2, 3));
  printf("%d\n", two_passes(2, 10, 20));
  return 0;
}
