// g24: statement expressions combined with compound literals and _Generic
// FEATURES: lang.gnu.stmt-expr
#include <stdio.h>
int main(void) {
  int *p = ({ (int[]){ 41, 42, 43 }; }) + 1;
  printf("%d\n", *p);
  int t = _Generic(({ 1; }), int: 100, default: 0);
  printf("%d\n", t);
  return 0;
}
