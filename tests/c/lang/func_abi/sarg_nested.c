// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.init.struct
// ORACLE: any
#include <stdio.h>
typedef struct { int a, b; } Inner;
typedef struct { Inner in; int c; } Outer;
static int osum(Outer o) { return o.in.a + o.in.b + o.c; }
static Outer bump(Outer o, int k) {
  o.in.a += k;
  o.in.b += k;
  o.c += k;
  return o;
}
int main(void) {
  Outer o = {{1, 2}, 3};
  printf("%d\n", osum(o));
  Outer p = bump(o, 10);
  printf("%d %d %d %d\n", p.in.a, p.in.b, p.c, osum(p));
  return 0;
}
