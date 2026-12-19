// FEATURES: lang.stmt.do
// MODE: run
#include <stdio.h>
int main(void) {
  /* do-while runs at least once even when the test is false */
  int ran = 0;
  do
    ran++;
  while (0);
  printf("ran=%d\n", ran);

  int i = 0, sum = 0;
  do {
    sum += i;
    i++;
  } while (i < 5);
  printf("sum=%d i=%d\n", sum, i);

  /* nested do-while */
  int a = 0;
  do {
    int b = 0;
    do {
      printf("%d%d ", a, b);
      b++;
    } while (b < 2);
    a++;
  } while (a < 2);
  printf("\n");
  return 0;
}
