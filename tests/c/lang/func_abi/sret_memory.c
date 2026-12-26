// FEATURES: lang.func.struct-ret-large lang.decl.struct lang.expr.member lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
typedef struct { long a, b, c; } L3;
static L3 mk(long a, long b, long c) { L3 r = {a, b, c}; return r; }
static L3 add3(L3 x, L3 y) {
  L3 r = {x.a + y.a, x.b + y.b, x.c + y.c};
  return r;
}
int main(void) {
  printf("%d\n", (int)sizeof(L3));
  L3 x = mk(1, 2, 3);
  L3 y = mk(10, 20, 30);
  L3 z = add3(x, y);
  printf("%ld %ld %ld\n", z.a, z.b, z.c);
  printf("%ld\n", mk(7, 8, 9).c);
  return 0;
}
