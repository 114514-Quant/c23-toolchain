// FEATURES: lang.decl.array-declarator lang.expr.const-expr
// MODE: run
// ORACLE: none
// C23 6.7.6.2p1 requires a positive array size, but GCC's default GNU dialect
// accepts zero-length arrays as an extension (with -Wpedantic diagnostics).
// The oracle harness compiles with -std=c2x, where gcc rejects them, so the
// oracle is disabled here.  Zero-size arrays (directly and via an ICE like
// `1 && 0`) have sizeof 0.
#include <stdio.h>
int a[0];
int z[1 && 0];
int main(void) {
  printf("%zu %zu\n", sizeof a, sizeof z);
  return 0;
}
