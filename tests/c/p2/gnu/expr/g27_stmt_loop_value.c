/* g27: statement expression value comes only from the last expression statement */
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
int g;
int main(void) {
  /* assignments inside the block run, but only the last expression's value is kept */
  int a = ({ g = 5; g * 2; });
  int b = ({ int t = 1; t = t + 1; t = t + 2; t; });
  printf("%d %d %d\n", a, b, g);
  return 0;
}
