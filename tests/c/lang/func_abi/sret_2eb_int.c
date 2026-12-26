// FEATURES: lang.func.struct-ret lang.decl.struct lang.expr.member lang.type.int-sizes
// ORACLE: any
#include <stdio.h>
typedef struct { long a, b; } L2;
typedef struct { int a, b, c; } I3;
static L2 mk_l2(long a, long b) { L2 r = {a, b}; return r; }
static I3 mk_i3(int a, int b, int c) { I3 r = {a, b, c}; return r; }
int main(void) {
  L2 x = mk_l2(11, 22);
  I3 y = mk_i3(1, 2, 3);
  printf("%ld %ld\n", x.a, x.b);
  printf("%d %d %d\n", y.a, y.b, y.c);
  printf("%ld\n", mk_l2(5, 6).a + mk_l2(7, 8).b);
  return 0;
}
