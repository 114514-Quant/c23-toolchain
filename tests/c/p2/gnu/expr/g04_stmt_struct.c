// g04: aggregate values from statement expressions
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
struct P { int x, y; };
int main(void) {
  struct P p = ({ struct P t = { 3, 9 }; t; });
  struct P q = ({ struct P a = { 1, 2 }, b = { 10, 20 }; (a.x < b.x) ? a : b; });
  printf("%d %d %d %d\n", p.x, p.y, q.x, q.y);
  return 0;
}
