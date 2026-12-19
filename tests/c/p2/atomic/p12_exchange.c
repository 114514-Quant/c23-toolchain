// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_exchange_n returns the previous value.
#include <stdio.h>
int main(void) {
  _Atomic int x = 7;
  int old = __atomic_exchange_n(&x, 9, 5);
  printf("%d %d\n", old, x);
  return 0;
}
