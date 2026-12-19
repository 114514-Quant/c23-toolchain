// FEATURES: lang.func.varargs lang.func.float-args lang.expr.addr-deref
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* int, double, pointer, int, double, pointer ... consumed in order */
static void mixed(int n, ...) {
  va_list ap;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    int iv = va_arg(ap, int);
    double dv = va_arg(ap, double);
    int *pp = va_arg(ap, int *);
    printf("%d %d %d\n", iv, (int)dv, *pp);
  }
  va_end(ap);
}

int main(void) {
  int x = 7, y = 8;
  mixed(2, 1, 2.5, &x, 3, 4.5, &y);
  return 0;
}
