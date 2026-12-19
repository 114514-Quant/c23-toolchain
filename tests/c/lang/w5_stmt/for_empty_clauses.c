// FEATURES: lang.stmt.for
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0;
  for (;;) {
    i++;
    if (i >= 3)
      break;
  }
  printf("i=%d\n", i);
  int n = 0, k = 0;
  for (; k < 2;) {
    n += 10;
    k++;
  }
  printf("n=%d k=%d\n", n, k);
  return 0;
}
