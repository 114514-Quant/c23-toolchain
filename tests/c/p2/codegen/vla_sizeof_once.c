// FEATURES: lang.expr.sizeof-vla lang.decl.vla
// MODE: run
// sizeof of a VLA whose size expression has side effects: the expression is evaluated
// exactly once, at the declaration (C23 6.7.6.3) - `sizeof` reuses the recorded size and
// must not re-run `k += 3`, nor observe later changes to `k`.
#include <stdio.h>
int main(void) {
  int k = 0;
  int w[k += 3];
  printf("%d %zu\n", k, sizeof w);
  int m = 2;
  int u[m * 3];
  m = 100;
  printf("%zu\n", sizeof u);
  return 0;
}
