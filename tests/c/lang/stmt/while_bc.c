// FEATURES: lang.stmt.while lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  /* break leaves the loop; continue skips to the test */
  int i = 0, sum = 0;
  while (1) {
    i++;
    if (i > 10)
      break;
    if (i % 2 == 0)
      continue;
    sum += i;
  }
  printf("sum=%d i=%d\n", sum, i);
  /* continue in a while still re-tests the condition */
  int n = 0, c = 0;
  while (n < 5) {
    n++;
    if (n == 3)
      continue;
    c += n;
  }
  printf("c=%d n=%d\n", c, n);
  return 0;
}
