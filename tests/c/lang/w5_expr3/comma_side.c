// FEATURES: lang.expr.comma
/* comma: left operand evaluated first, then discarded */
#include <stdio.h>
int main(void) {
  int i = 0, x;
  x = (i++, i++, i);
  printf("%d %d\n", x, i);
  int j = 0;
  x = (j += 2, j * 10);
  printf("%d %d\n", x, j);
  return 0;
}
