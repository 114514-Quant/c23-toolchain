// FEATURES: lang.func.varargs lang.func.struct-arg
// MODE: run
#include <stdio.h>
#include <stdarg.h>

struct pair { int a, b; };

/* read k struct pairs, sum all fields */
static int sum_pairs(int k, ...) {
  va_list ap;
  int s = 0;
  va_start(ap, k);
  for (int i = 0; i < k; i++) {
    struct pair p = va_arg(ap, struct pair);
    s += p.a + p.b;
  }
  va_end(ap);
  return s;
}

int main(void) {
  struct pair a = {1, 2}, b = {3, 4}, c = {5, 6}, d = {7, 8};
  printf("%d\n", sum_pairs(4, a, b, c, d));
  printf("%d\n", sum_pairs(1, a));
  return 0;
}
