// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>
/* structs passed by value are copies of the argument */
struct Pt { int x; int y; };
struct Big { long a, b, c, d, e, f; };

static int sum_pt(struct Pt p) { p.x += 100; return p.x + p.y; }
static long sum_big(struct Big g) { return g.a + g.b + g.c + g.d + g.e + g.f; }

int main(void) {
  struct Pt p = { 1, 2 };
  struct Big g = { 1, 2, 3, 4, 5, 6 };
  int s = sum_pt(p);
  printf("%d %d %d\n", s, p.x, p.y);
  printf("%ld\n", sum_big(g));
  return 0;
}
