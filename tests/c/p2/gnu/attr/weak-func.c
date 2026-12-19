// FEATURES: lang.gnu.attr-weak lang.decl.linkage-multi-tu
// MODE: run
// FILES: aux/weakfn.c
#include <stdio.h>
int wf(void) { return 2; }
extern int call_weak(void);
int main(void) {
  printf("%d %d\n", wf(), call_weak());
  return 0;
}
