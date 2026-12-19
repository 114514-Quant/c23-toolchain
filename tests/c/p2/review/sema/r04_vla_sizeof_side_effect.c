// FEATURES: lang.decl.vla lang.expr.sizeof-vla
// MODE: run
// The size expression of a VLA is evaluated once at declaration, side effects
// included (C11 6.7.6.2p7); sizeof of the completed VLA no longer re-evaluates it.
#include <stdio.h>
int main(void) {
  int n = 3;
  int a[n++];
  printf("%d %d\n", n, (int)sizeof(a));
  return 0;
}
