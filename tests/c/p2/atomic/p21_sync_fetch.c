// FEATURES: lang.atomic.builtins
#include <stdio.h>
int main(void) {
  int x = 100;
  int a = __sync_fetch_and_add(&x, 5);
  int b = __sync_fetch_and_sub(&x, 5);
  int c = __sync_fetch_and_or(&x, 1);
  int d = __sync_fetch_and_and(&x, 0xFE);
  int e = __sync_fetch_and_xor(&x, 3);
  printf("%d %d %d %d %d %d\n", a, b, c, d, e, x);
  return 0;
}
