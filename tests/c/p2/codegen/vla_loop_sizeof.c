// MODE: run
// FEATURES: lang.decl.vla lang.expr.sizeof-vla lang.stmt.for
// A VLA declared inside a loop body: each iteration allocates and `sizeof` inside the
// same block sees that iteration's size.
#include <stdio.h>
int main(void) {
  long total = 0;
  for (int i = 1; i <= 3; i++) {
    int v[i * 2];
    total += (long)sizeof v;
  }
  printf("%ld\n", total);
  return 0;
}
