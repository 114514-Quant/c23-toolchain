// FEATURES: lang.stmt.while lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0, sum = 0;
  while (1) {
    i++;
    if (i > 10)
      break;
    if (i % 2)
      continue;
    sum += i;
  }
  printf("i=%d sum=%d\n", i, sum);
  return 0;
}
