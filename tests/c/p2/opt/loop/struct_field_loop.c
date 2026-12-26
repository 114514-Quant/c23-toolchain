// p2/opt/loop/struct_field_loop: member loads and stores through a struct
// array and through a struct pointer inside loops — repeated loads of the same
// member with no intervening store may be reused, stores must stay ordered.
// FEATURES: lang.expr.member lang.stmt.for lang.decl.struct lang.expr.addr-deref
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

struct P { int x, y; };

static struct P pts[6] = { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 }, { 9, 10 }, { 11, 12 } };

static long member_sum(void) {
  long s = 0;
  for (int i = 0; i < 6; i++)
    s += pts[i].x * pts[i].y + pts[i].x; /* pts[i].x loaded twice, no store between */
  return s;
}

static void scale(struct P *p, int k, int n) {
  for (int i = 0; i < n; i++) {
    p[i].x = p[i].x * k;
    p[i].y = p[i].y + k;
  }
}

int main(void) {
  long s1 = member_sum();
  scale(pts, 2, 6);
  long s2 = 0;
  for (int i = 0; i < 6; i++)
    s2 += pts[i].x + pts[i].y;
  printf("%ld %ld\n", s1, s2);
  for (int i = 0; i < 6; i++)
    printf("%d %d\n", pts[i].x, pts[i].y);
  return 0;
}
