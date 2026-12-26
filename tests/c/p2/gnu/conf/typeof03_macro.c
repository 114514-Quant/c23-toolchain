// FEATURES: lang.gnu.typeof
// MODE: run
#include <stdio.h>

#define SWAP(a, b) do { __typeof__(a) _tmp = (a); (a) = (b); (b) = _tmp; } while (0)

int main(void) {
  int a = 1, b = 2;
  SWAP(a, b);
  printf("%d %d\n", a, b);
  long l = 7L, m = 8L;
  SWAP(l, m);
  printf("%ld %ld\n", l, m);
  char c = 'x', d = 'y';
  SWAP(c, d);
  printf("%c %c\n", c, d);
  double f = 1.5, g = 2.5;
  SWAP(f, g);
  printf("%d %d\n", f == 2.5, g == 1.5);
  return 0;
}
