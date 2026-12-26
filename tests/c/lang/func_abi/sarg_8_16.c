// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.type.int-sizes
// ORACLE: any
#include <stdio.h>
typedef struct { long a; } L1;
typedef struct { int a; long b; } IL;
typedef struct { long a, b; } L2;
static long useL1(L1 s) { return s.a * 3; }
static long useIL(IL s, IL t) { return s.a * 1000000L + s.b * 1000 + t.a * 10 + t.b; }
static long useL2(L2 s) { return s.a * 100 + s.b; }
int main(void) {
  L1 x = {7};
  IL y = {1, 2};
  IL z = {3, 4};
  L2 w = {5, 6};
  printf("%ld\n", useL1(x));
  printf("%ld\n", useIL(y, z));
  printf("%ld\n", useL2(w));
  return 0;
}
