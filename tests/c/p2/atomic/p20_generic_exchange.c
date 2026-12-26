// FEATURES: lang.atomic.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  _Atomic int x = 1;
  int nv = 2, old = 0;
  __atomic_exchange(&x, &nv, &old, 5);
  printf("%d %d %d\n", x, old, nv);
  return 0;
}
