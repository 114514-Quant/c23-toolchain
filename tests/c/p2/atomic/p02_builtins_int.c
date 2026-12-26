// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_* builtins: fetch_add, exchange, compare_exchange.
#include <stdio.h>
int main(void) {
  _Atomic int x = 10;
  int old = __atomic_fetch_add(&x, 3, 5);
  int prev = __atomic_exchange_n(&x, 100, 5);
  int expected = 100, desired = 7;
  int ok = __atomic_compare_exchange_n(&x, &expected, desired, 0, 5, 5);
  printf("%d %d %d %d %d\n", old, prev, x, ok, expected);
  return 0;
}
