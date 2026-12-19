// g05: nested statement expressions
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
int main(void) {
  int a = ({ int x = ({ 5; }); x * 2; });
  int b = ({ int y = ({ int z = 3; z + 1; }); y + ({ 10; }); });
  printf("%d %d\n", a, b);
  return 0;
}
