// g02: loops and declarations inside a statement expression
// FEATURES: lang.gnu.stmt-expr lang.stmt.while lang.stmt.for lang.expr.assign
#include <stdio.h>
int main(void) {
  int sum = ({ int i, s = 0; for (i = 1; i <= 10; i++) s += i; s; });
  int cnt = ({ int i = 0; while (i < 100) i++; i; });
  printf("%d %d\n", sum, cnt);
  return 0;
}
