// FEATURES: lang.func.struct-ret lang.decl.struct lang.expr.member lang.type.double-arith
// ORACLE: any
#include <stdio.h>
typedef struct { int i; double d; } ID;
typedef struct { double d; int i; } DI;
static ID mk_id(int i, double d) { ID r = {i, d}; return r; }
static DI mk_di(double d, int i) { DI r = {d, i}; return r; }
int main(void) {
  ID a = mk_id(3, 1.5);
  DI b = mk_di(2.5, 4);
  printf("%d %d\n", a.i, (int)(a.d * 2));
  printf("%d %d\n", (int)(b.d * 2), b.i);
  printf("%d\n", (int)(a.d * 10 + a.i + b.d * 10 + b.i));
  return 0;
}
