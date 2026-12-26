// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.expr.call
// ORACLE: any
#include <stdio.h>
typedef struct { int x; } S1;
typedef struct { short a; char b; } S2;
typedef struct { char c[3]; } S3;
static int use1(S1 s) { s.x = s.x * 2; return s.x; }
static int use2(S2 s) { return s.a * 100 + s.b; }
static int use3(S3 s) { return s.c[0] + s.c[1] * 10 + s.c[2] * 100; }
int main(void) {
  S1 a = {21};
  S2 b = {3, 7};
  S3 c = {{1, 2, 3}};
  printf("%d %d %d\n", use1(a), use2(b), use3(c));
  printf("%d\n", a.x);
  return 0;
}
