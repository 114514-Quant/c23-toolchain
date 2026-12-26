// g10: pointer results from statement expressions
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
int g = 9;
int arr[4] = { 10, 20, 30, 40 };
int main(void) {
  int *p = ({ &g; });
  int *q = ({ int i = 2; &arr[i]; });
  printf("%d %d\n", *p, *q);
  *p = 11;
  printf("%d\n", g);
  return 0;
}
