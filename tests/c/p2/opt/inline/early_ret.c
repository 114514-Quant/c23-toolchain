#include <stdio.h>
// FEATURES: lang.opt.inline lang.stmt.return lang.stmt.if lang.expr.logical
// ORACLE: any
static int first_neg(const int *a, int n) {
  for (int i = 0; i < n; i++)
    if (a[i] < 0) return a[i];
  return 0;
}
int main(void) {
  int a[5] = { 3, 1, -4, 1, 5 };
  int b[3] = { 1, 2, 3 };
  printf("%d %d\n", first_neg(a, 5), first_neg(b, 3));
  return 0;
}
