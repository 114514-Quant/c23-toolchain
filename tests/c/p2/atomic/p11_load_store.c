// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_store_n / __atomic_load_n.
#include <stdio.h>
int main(void) {
  _Atomic int x = 1;
  __atomic_store_n(&x, 42, 5);
  int v = __atomic_load_n(&x, 5);
  printf("%d\n", v);
  return 0;
}
