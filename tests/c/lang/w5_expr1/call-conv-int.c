// FEATURES: lang.func.prototype-conv
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
int sum3(int n, ...) {
  va_list ap;
  int s = 0;
  int i;
  va_start(ap, n);
  for (i = 0; i < n; i++) s += va_arg(ap, int);
  va_end(ap);
  return s;
}
int main(void) {
  /* char and short undergo default argument promotions in variadic calls */
  char c = 100;
  short s = 300;
  printf("%d\n", sum3(3, c, s, 5));
  return 0;
}
