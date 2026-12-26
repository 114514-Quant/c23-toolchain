// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.type.double-arith
// ORACLE: any
#include <stdio.h>
typedef struct { int i; double d; } ID;
typedef struct { double d; int i; } DI;
static double use_id(ID s) { return s.i * 100 + s.d * 10; }
static double use_di(DI s) { return s.d * 10 + s.i * 100; }
int main(void) {
  ID a = {3, 1.5};
  DI b = {2.5, 4};
  printf("%d\n", (int)use_id(a));
  printf("%d\n", (int)use_di(b));
  printf("%d\n", (int)(use_id(a) + use_di(b)));
  return 0;
}
