// FEATURES: lang.decl.struct lang.expr.member lang.type.float-conv
// ORACLE: any
#include <stdio.h>
/* structs are compared field by field (no == on whole struct) */
struct P { int x; int y; };
struct Q { double d; long l; };

static int peq(struct P a, struct P b) { return a.x == b.x && a.y == b.y; }

int main(void) {
  struct P a = { 1, 2 }, b = { 1, 2 }, c = { 1, 3 };
  printf("%d %d %d\n", peq(a, b), peq(a, c), a.x == c.x);
  struct Q q1 = { 1.5, 10 }, q2 = { 1.5, 11 };
  printf("%d %d\n", q1.d == q2.d, q1.l != q2.l);
  return 0;
}
