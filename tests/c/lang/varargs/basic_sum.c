// FEATURES: lang.func.varargs lang.func.definition
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>

static int vsum(int n, ...) {
  va_list ap;
  int s = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

int main(void) {
  printf("%d\n", vsum(3, 1, 2, 3));
  printf("%d\n", vsum(5, 10, 20, 30, 40, 50));
  printf("%d\n", vsum(1, 7));
  printf("%d\n", vsum(0));
  return 0;
}
