// FEATURES: lang.atomic.qualifier
#include <stdio.h>
int main(void) {
  _Atomic int x = 10;
  int a = x++;
  int b = ++x;
  int c = --x;
  int d = x--;
  printf("%d %d %d %d %d\n", a, b, c, d, x);
  return 0;
}
