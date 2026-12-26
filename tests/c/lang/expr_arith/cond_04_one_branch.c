// FEATURES: lang.expr.conditional lang.expr.logical
// ORACLE: any
#include <stdio.h>
int hits = 0;
int f(int v) { hits++; return v; }
int main(void) {
  /* only the selected branch is evaluated */
  int r = f(1) ? f(10) : f(20);
  printf("%d %d\n", r, hits);       /* 10 2 */
  hits = 0;
  r = f(0) ? f(10) : f(20);
  printf("%d %d\n", r, hits);       /* 20 2 */
  /* division in unevaluated branch is fine */
  int d = 0;
  r = d != 0 ? 100 / d : -1;
  printf("%d\n", r);
  /* assignment selected by conditional */
  int a = 0, b = 0;
  if (1) a = 5; else b = 5;
  printf("%d %d\n", a, b);
  return 0;
}
