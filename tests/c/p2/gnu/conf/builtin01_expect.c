// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 5;
  int r = 0;
  if (__builtin_expect(x, 1))
    r += 1;
  if (__builtin_expect(x == 5, 0))
    r += 10;
  printf("%d\n", r);
  printf("%d\n", __builtin_expect(7, 0));
  printf("%ld\n", __builtin_expect(100L, 0L));
  return 0;
}
