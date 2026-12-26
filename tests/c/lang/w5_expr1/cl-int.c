// FEATURES: lang.init.compound-literal
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* a scalar compound literal is a modifiable lvalue */
  int *p = &(int){42};
  *p = *p + 1;
  printf("%d %d\n", *p, (int){7});
  return 0;
}
