// FEATURES: pp.null-directive
// ORACLE: any
// C23 6.10.9p1: the null directive "#" consists of just the # and has no effect.
#include <stdio.h>
#
int main(void) {
  int x = __LINE__;
#
  int y = __LINE__;
  /* the null directive still occupies its own line */
  printf("%d\n", y - x == 2);
  return 0;
}
