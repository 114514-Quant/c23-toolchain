// FEATURES: pp.line
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = __LINE__;
#line 100
  int b = __LINE__;
#line 200
  int c = __LINE__;
  printf("%d %d %d %d\n", a, b, c, __LINE__);
  return 0;
}
