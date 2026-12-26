// FEATURES: lang.stmt.do lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  /* continue in do-while jumps to the controlling expression */
  int i = 0, sum = 0;
  do {
    i++;
    if (i == 2 || i == 4)
      continue;
    sum += i;
  } while (i < 6);
  printf("sum=%d i=%d\n", sum, i);

  /* break in do-while */
  int j = 0, hits = 0;
  do {
    j++;
    if (j == 3)
      break;
    hits++;
  } while (1);
  printf("hits=%d j=%d\n", hits, j);
  return 0;
}
