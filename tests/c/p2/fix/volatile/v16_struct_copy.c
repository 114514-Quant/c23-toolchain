// v16: whole-object copy of a volatile-qualified struct: the aggregate copy
// reads every member of the source and writes every member of the destination;
// the values must be exactly the ones stored.
// FEATURES: lang.type.qualifiers lang.decl.struct lang.expr.assign libc.stdio.printf
// MODE: run
#include <stdio.h>
struct P { int x, y; };
volatile struct P vp;
struct P np;
int main(void) {
  vp.x = 1;
  vp.y = 2;
  np = vp;
  vp.x = np.x + np.y;
  printf("%d %d %d\n", np.x, np.y, vp.x);
  return 0;
}
