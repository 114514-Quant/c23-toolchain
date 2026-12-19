/* g30: statement expressions with side effects in conditions; choose_expr in a macro */
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
#define SWAP(a, b) ({ int _t = (a); (a) = (b); (b) = _t; })
int main(void) {
  int x = 1, y = 2;
  SWAP(x, y);
  printf("%d %d\n", x, y);
  return 0;
}
