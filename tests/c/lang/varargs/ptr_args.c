// FEATURES: lang.func.varargs lang.expr.addr-deref
// MODE: run
#include <stdio.h>
#include <stdarg.h>

static void show(int n, ...) {
  va_list ap;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    int *p = va_arg(ap, int *);
    printf("%d ", *p);
  }
  va_end(ap);
  printf("\n");
}

int main(void) {
  int a = 11, b = 22, c = 33;
  show(3, &a, &b, &c);
  return 0;
}
