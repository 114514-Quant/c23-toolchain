// FEATURES: lang.expr.member
// ORACLE: any
#include <stdio.h>
struct S { int v; struct S *next; };
int main(void) {
  struct S b = {2, 0};
  struct S a = {1, &b};
  printf("%d %d %d\n", a.v, a.next->v, (&a)->next->v + a.v);
  return 0;
}
