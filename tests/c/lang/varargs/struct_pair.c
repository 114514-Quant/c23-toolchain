// FEATURES: lang.func.varargs lang.func.struct-arg
// MODE: run
#include <stdio.h>
#include <stdarg.h>

struct pair { int a, b; };

static int pick(int n, ...) {
  va_list ap;
  int s = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    struct pair p = va_arg(ap, struct pair);
    s += p.a * 100 + p.b;
  }
  va_end(ap);
  return s;
}

int main(void) {
  struct pair p = {1, 2};
  struct pair q = {3, 4};
  printf("%d\n", pick(2, p, q)); /* 102 + 304 = 406 */
  return 0;
}
