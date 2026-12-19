// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.subscript lang.stmt.for
// ORACLE: any
#include <stdio.h>
typedef struct { int v[3]; } V3;
typedef struct { char s[8]; } S8;
typedef struct { double d[2]; } D2;
static int vsum(V3 s) { return s.v[0] + s.v[1] + s.v[2]; }
static int ssum(S8 s) {
  int t = 0;
  for (int i = 0; i < 8; i++) t += s.s[i];
  return t;
}
static double dsum(D2 s) { return s.d[0] * 10 + s.d[1]; }
int main(void) {
  V3 a = {{1, 2, 3}};
  S8 b = {{1, 2, 3, 4, 5, 6, 7, 8}};
  D2 c = {{1.5, 2.5}};
  printf("%d %d %d\n", vsum(a), ssum(b), (int)(dsum(c) * 2));
  return 0;
}
