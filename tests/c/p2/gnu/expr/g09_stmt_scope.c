// g09: statement expression locals are scoped to the block and can shadow
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
int main(void) {
  int x = 1;
  int y = ({ int x = 100; x + 1; });
  /* y = 101, outer x unchanged */
  printf("%d %d\n", x, y);
  ({ int x = 50; x = x + 1; (void)x; });
  printf("%d\n", x);
  return 0;
}
