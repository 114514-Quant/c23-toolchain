// FEATURES: lang.expr.generic
// MODE: run
#include <stdio.h>
int calls = 0;
static int bump(void) { calls++; return 0; }
int main(void) {
  int x = 1;
  int r = _Generic(x, int: 1, double: bump(), default: 2);
  printf("%d %d\n", r, calls);
  r = _Generic(x + 0.0, int: bump(), double: 7, default: 0);
  printf("%d %d\n", r, calls);
  return 0;
}
