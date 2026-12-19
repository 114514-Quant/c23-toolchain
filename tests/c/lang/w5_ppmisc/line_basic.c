// FEATURES: pp.line
// ORACLE: any
// C23 6.10.6: #line sets the line number of the following source line.
#include <stdio.h>
int main(void) {
  int a = __LINE__;
#line 100
  int b = __LINE__;
  int c = __LINE__;
  printf("%d %d %d\n", a, b, c);
  return 0;
}
