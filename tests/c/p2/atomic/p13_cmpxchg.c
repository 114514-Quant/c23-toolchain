// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_compare_exchange_n: on failure the current value is stored to *expected.
#include <stdio.h>
int main(void) {
  _Atomic int x = 5;
  int e1 = 5, e2 = 6;
  _Bool ok1 = __atomic_compare_exchange_n(&x, &e1, 10, 0, 5, 5);
  _Bool ok2 = __atomic_compare_exchange_n(&x, &e2, 20, 0, 5, 5);
  printf("%d %d %d %d %d\n", ok1, ok2, x, e1, e2);
  return 0;
}
