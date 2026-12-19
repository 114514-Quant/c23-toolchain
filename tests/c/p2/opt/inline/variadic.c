// FEATURES: lang.opt.inline lang.func.varargs lang.func.va-copy lang.expr.arith
// ORACLE: any
#include <stdarg.h>
#include <stdio.h>
static int sumall(int n, ...) {
  va_list ap, ap2;
  va_start(ap, n);
  va_copy(ap2, ap);
  int s = 0;
  for (int i = 0; i < n; i++) s += va_arg(ap, int);
  va_end(ap);
  int s2 = 0;
  for (int i = 0; i < n; i++) s2 += va_arg(ap2, int);
  va_end(ap2);
  if (s != s2) return -1;
  return s;
}
int main(void) {
  printf("%d %d\n", sumall(3, 10, 20, 30), sumall(5, 1, 2, 3, 4, 5));
  return 0;
}
