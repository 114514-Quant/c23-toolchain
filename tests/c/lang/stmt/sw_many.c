// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
/* a dense multi-case switch with grouped labels */
static int classify(int x) {
  switch (x) {
  case 0:
  case 1:
  case 2:
  case 3:
    return 1;
  case 4:
  case 5:
    return 2;
  case 10:
  case 20:
  case 30:
    return 3;
  default:
    return 0;
  }
}
int main(void) {
  int sum = 0;
  for (int i = 0; i <= 30; i++)
    sum += classify(i);
  printf("sum=%d\n", sum);
  printf("%d %d %d\n", classify(-1), classify(100), classify(15));
  return 0;
}
