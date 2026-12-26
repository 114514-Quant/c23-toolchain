// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_load / __atomic_store with memory pointers.
#include <stdio.h>
int main(void) {
  _Atomic int x = 3;
  int out = 0;
  __atomic_load(&x, &out, 5);
  printf("%d\n", out);
  int in = 8;
  __atomic_store(&x, &in, 5);
  printf("%d\n", x);
  return 0;
}
