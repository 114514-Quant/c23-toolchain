// FEATURES: lang.func.varargs
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* a variadic call with zero variadic arguments; va_start/va_end still valid */
static int f(int x, ...) {
  va_list ap;
  int r;
  va_start(ap, x);
  r = x * 2;
  va_end(ap);
  return r;
}

int main(void) {
  printf("%d\n", f(21));
  printf("%d\n", f(0));
  return 0;
}
