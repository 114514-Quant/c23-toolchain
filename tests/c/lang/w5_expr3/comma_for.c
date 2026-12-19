// FEATURES: lang.expr.comma
/* comma in the for loop */
#include <stdio.h>
int main(void) {
  int i, j, n = 0;
  for (i = 0, j = 10; i < j; i++, j--)
    n++;
  printf("%d %d %d\n", i, j, n);
  return 0;
}
