// FEATURES: pp.func-macro
// MODE: run
// The macro evaluates one or the other of its arguments a second time:
// each argument expression still ends up evaluated exactly once here.
#include <stdio.h>
#define max(a, b) ((a) > (b) ? (a) : (b))
int main(void) {
  int i = 0;
  int m = max(i++, 5);
  printf("%d %d\n", m, i);
  int j = 0;
  int n = max(3, j++);
  printf("%d %d\n", n, j);
  return 0;
}
