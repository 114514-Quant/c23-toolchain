// g11: statement expressions in call arguments and combined with operators
// FEATURES: lang.gnu.stmt-expr lang.expr.call lang.expr.assign
#include <stdio.h>
int twice(int x) { return 2 * x; }
int add(int a, int b) { return a + b; }
int main(void) {
  int a = twice(({ int t = 21; t; }));
  int b = add(({ 1 + 1; }), ({ 2 + 2; }));
  int c = ({ int t = 5; t; }) * ({ int u = 6; u; });
  printf("%d %d %d\n", a, b, c);
  return 0;
}
