// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

int add(int a, int b) { return a + b; }

int main(void) {
  int x = add(2, 3);
  int y = add(x, 10);
  printf("%d %d\n", x, y);
  return 0;
}
