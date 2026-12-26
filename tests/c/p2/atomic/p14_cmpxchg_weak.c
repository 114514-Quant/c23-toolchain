// FEATURES: lang.atomic.builtins
#include <stdio.h>
int main(void) {
  _Atomic int x = 3;
  int e = 4;
  int guard = 0;
  while (!__atomic_compare_exchange_n(&x, &e, 99, 1, 5, 5)) {
    if (++guard > 10) break;
  }
  printf("%d %d %d\n", x, e, guard);
  return 0;
}
