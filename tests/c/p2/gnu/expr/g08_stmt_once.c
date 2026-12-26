// g08: the classic MAX macro — the last expression statement is evaluated exactly once
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
#define MAX(a, b) ({ int _a = (a), _b = (b); _a > _b ? _a : _b; })
int main(void) {
  int i = 3, j = 10;
  int m = MAX(i++, j);
  /* i incremented exactly once: m = 10, i = 4 */
  printf("%d %d\n", m, i);
  int k = 2;
  int n = MAX(k, 5);
  printf("%d %d\n", n, k);
  return 0;
}
