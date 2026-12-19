// FEATURES: lang.decl.inline lang.decl.linkage-multi-tu
// FILES: aux/m06_def.c
// C99-style inline definition here; the external definition lives in another TU.
#include <stdio.h>
inline int f(int x) { return x + 1; }
int main(void) {
  printf("%d\n", f(41));
  return 0;
}
