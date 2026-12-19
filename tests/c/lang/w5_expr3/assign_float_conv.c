// FEATURES: lang.expr.assign
// ORACLE: any
/* truncation toward zero on float->int assignment */
#include <stdio.h>
int main(void) {
  int i;
  i = 3.9;
  printf("%d\n", i);
  i = -3.9;
  printf("%d\n", i);
  return 0;
}
