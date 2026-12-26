// FEATURES: lang.func.struct-ret-large lang.func.many-args lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>
typedef struct { long a, b, c, d; } L4;
static L4 scale(long a, long b, long c, long d, long k) {
  L4 r = {a * k, b * k, c * k, d * k};
  return r;
}
static long total(L4 s) { return s.a + s.b + s.c + s.d; }
int main(void) {
  L4 x = scale(1, 2, 3, 4, 10);
  printf("%ld %ld %ld %ld\n", x.a, x.b, x.c, x.d);
  printf("%ld\n", total(scale(1, 2, 3, 4, 100)));
  return 0;
}
