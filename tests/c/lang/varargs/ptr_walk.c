// FEATURES: lang.func.varargs lang.expr.pointer-arith
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* sum an array whose base and length come through the varargs */
static int array_sum(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int *base = va_arg(ap, int *);
  int len = va_arg(ap, int);
  va_end(ap);
  int s = 0;
  for (int i = 0; i < len; i++)
    s += base[i];
  return s;
}

int main(void) {
  int a[] = {1, 2, 3, 4, 5};
  int b[] = {10, 20, 30};
  printf("%d\n", array_sum(2, a, 5));
  printf("%d\n", array_sum(2, b, 3));
  return 0;
}
