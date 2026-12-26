// FEATURES: lang.stmt.for lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  /* continue runs the increment expression */
  int sum = 0;
  for (int i = 0; i < 10; i++) {
    if (i % 3 == 0)
      continue;
    sum += i;
  }
  printf("sum=%d\n", sum);

  /* break skips increment and test */
  int j = 0;
  for (j = 0; j < 100; j++) {
    if (j == 7)
      break;
  }
  printf("j=%d\n", j);

  /* nested loops: break/continue affect the innermost only */
  int marks = 0;
  for (int a = 0; a < 3; a++) {
    for (int b = 0; b < 5; b++) {
      if (b == 2)
        break;
      if (a == 2)
        continue;
      marks++;
    }
  }
  printf("marks=%d\n", marks);
  return 0;
}
