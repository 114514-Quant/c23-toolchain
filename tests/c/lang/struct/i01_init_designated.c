// FEATURES: lang.init.struct lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>

struct P { int a; int b; int c; };
struct N { int x; struct P p; int arr[4]; };

int main(void) {
  struct P p1 = { .c = 3, .a = 1, .b = 2 }; /* out of order */
  struct P p2 = { .b = 20 };                 /* rest zero */
  struct P p3 = { 5, .c = 7 };               /* mix: a=5, b=0, c=7 */
  struct N n = { .p = { .b = 2 }, .arr = { [3] = 9, [1] = 8 }, .x = 1 };
  printf("%d %d %d\n", p1.a, p1.b, p1.c);
  printf("%d %d %d\n", p2.a, p2.b, p2.c);
  printf("%d %d %d\n", p3.a, p3.b, p3.c);
  printf("%d %d %d\n", n.x, n.p.a, n.p.b);
  printf("%d %d %d %d\n", n.arr[0], n.arr[1], n.arr[2], n.arr[3]);
  return 0;
}
