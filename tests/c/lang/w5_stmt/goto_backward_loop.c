// FEATURES: lang.stmt.goto
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0, sum = 0;
top:
  sum += i;
  i++;
  if (i < 4)
    goto top;
  printf("sum=%d i=%d\n", sum, i);
  return 0;
}
