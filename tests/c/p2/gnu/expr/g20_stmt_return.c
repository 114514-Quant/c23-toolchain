/* g20: statement expressions in return statements and function arguments */
// FEATURES: lang.gnu.stmt-expr lang.stmt.return lang.expr.call
#include <stdio.h>
int f(void) { return ({ int a = 6, b = 8; a + b; }); }
int g(int x) { return x * ({ 3; }); }
int main(void) {
  printf("%d %d\n", f(), g(4));
  return 0;
}
