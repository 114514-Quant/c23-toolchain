// g03: statement expressions with no value (void) used as statements
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
int g;
int main(void) {
  ({ g = 1; });
  ({ g++; g++; });
  ({ int t = g * 10; g = t; });
  printf("%d\n", g);
  return 0;
}
