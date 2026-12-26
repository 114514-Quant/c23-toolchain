// FEATURES: lang.expr.logical
/* sequence point: the left operand's side effects are complete before the right is evaluated */
#include <stdio.h>
int main(void) {
  int i = 0, r;
  r = i++ && i;
  printf("%d %d\n", r, i);
  i = 1;
  r = i++ && i;
  printf("%d %d\n", r, i);
  i = 0;
  r = i++ || i;
  printf("%d %d\n", r, i);
  i = 5;
  r = i-- || i;
  printf("%d %d\n", r, i);
  return 0;
}
