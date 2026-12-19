// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_<op>_fetch: return the new value.
#include <stdio.h>
int main(void) {
  _Atomic int x = 0;
  int a = __atomic_add_fetch(&x, 5, 5);
  int b = __atomic_sub_fetch(&x, 2, 5);
  int c = __atomic_or_fetch(&x, 8, 5);
  int d = __atomic_and_fetch(&x, 14, 5);
  int e = __atomic_xor_fetch(&x, 15, 5);
  int f = __atomic_nand_fetch(&x, 0, 5);
  printf("%d %d %d %d %d %d\n", a, b, c, d, e, f);
  return 0;
}
