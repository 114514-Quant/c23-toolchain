// FEATURES: lang.func.varargs
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
static int sum(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int s = 0;
  for (int i = 0; i < n; i++) s += va_arg(ap, int);
  va_end(ap);
  return s;
}
int main(void) {
  printf("%d %d\n", sum(3, 10, 20, 12), sum(1, 42));
  return 0;
}
