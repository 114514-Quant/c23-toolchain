// g01: statement expression value: the value of the last expression statement
// FEATURES: lang.gnu.stmt-expr lang.expr.assign lang.stmt.return
#include <stdio.h>
int main(void) {
  int m = ({ int a = 4, b = 7; a > b ? a : b; });
  int n = ({ 3 + 4; });
  int v = ({ int t = 10; t * 2; });
  printf("%d %d %d\n", m, n, v);
  return 0;
}
