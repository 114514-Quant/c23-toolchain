// FEATURES: lang.stmt.for lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  /* nested for loops with early exit from both via goto-free logic */
  int pairs = 0;
  for (int i = 0; i < 4; i++) {
    if (i == 3)
      break;
    for (int j = 0; j < 4; j++) {
      if (j > i)
        break;
      pairs++;
    }
  }
  printf("pairs=%d\n", pairs);

  /* continue in the outer loop from inside the inner loop */
  int sum = 0;
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 2; j++) {
      if (j == 1)
        break;
      if (i == 2)
        continue;
      sum += 10;
    }
    sum += 1;
  }
  printf("sum=%d\n", sum);
  return 0;
}
