// FEATURES: lang.stmt.while
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0, sum = 0;
  while (i < 5) {
    sum += i;
    i++;
  }
  printf("sum=%d i=%d\n", sum, i);
  /* while with a false condition initially: body never runs */
  int ran = 0;
  while (0)
    ran = 1;
  printf("ran=%d\n", ran);
  /* nested while */
  int a = 0, b = 0;
  while (a < 3) {
    b = 0;
    while (b < 2) {
      printf("%d,%d ", a, b);
      b++;
    }
    a++;
  }
  printf("\n");
  return 0;
}
