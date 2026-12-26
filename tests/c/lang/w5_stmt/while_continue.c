// FEATURES: lang.stmt.while
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0, n = 0;
  while (i < 6) {
    i++;
    if (i % 2)
      continue;
    n++;
  }
  printf("n=%d i=%d\n", n, i);
  return 0;
}
