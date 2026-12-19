// FEATURES: lang.atomic.builtins
#include <stdio.h>
int main(void) {
  int x = 0;
  int a = __sync_add_and_fetch(&x, 5);
  int b = __sync_sub_and_fetch(&x, 2);
  int c = __sync_or_and_fetch(&x, 4);
  int d = __sync_and_and_fetch(&x, 5);
  printf("%d %d %d %d\n", a, b, c, d);
  return 0;
}
