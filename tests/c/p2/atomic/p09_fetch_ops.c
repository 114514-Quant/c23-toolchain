// FEATURES: lang.atomic.builtins
// MODE: run
// __atomic_fetch_<op>: return the old value.
#include <stdio.h>
int main(void) {
  _Atomic int x = 100;
  int a = __atomic_fetch_add(&x, 1, 5);
  int b = __atomic_fetch_sub(&x, 2, 5);
  int c = __atomic_fetch_or(&x, 0x10, 5);
  int d = __atomic_fetch_and(&x, 0x7F, 5);
  int e = __atomic_fetch_xor(&x, 0x0F, 5);
  int f = __atomic_fetch_nand(&x, 0x0F, 5);
  printf("%d %d %d %d %d %d %d\n", a, b, c, d, e, f, x);
  return 0;
}
