// FEATURES: lang.decl.inline lang.decl.linkage-multi-tu
// FILES: aux/extern_inline_def.c
// extern inline declares: the external definition lives in another TU.
#include <stdio.h>
extern inline int f(int x);
int main(void) {
  printf("%d\n", f(40));
  return 0;
}
