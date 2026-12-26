// MODE: run
// FEATURES: lang.stmt.goto lang.expr.call lang.stmt.for
// Values live across a conditional branch whose target block uses them: the branch
// target must be a CFG successor of the jump, or the allocator frees the values early.
#include <stdio.h>
static int f(int x) { return x * 3; }
int main(void) {
  int a = 0, b = 0, c = 7;
  for (int i = 0; i < 6; i++) {
    int t = f(i);
    int u = t + c;
    if (i & 1) goto odd;
    a += t + u;
    continue;
  odd:
    b += t * 2 + c;
  }
  printf("%d %d\n", a, b);
  return 0;
}
