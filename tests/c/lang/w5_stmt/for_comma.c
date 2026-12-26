// FEATURES: lang.stmt.for
// MODE: run
#include <stdio.h>
int main(void) {
  int i, j, n = 0;
  for (i = 0, j = 10; i < j; i++, j--)
    n++;
  printf("n=%d i=%d j=%d\n", n, i, j);
  return 0;
}
