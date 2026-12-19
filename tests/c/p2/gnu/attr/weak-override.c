// FEATURES: lang.gnu.attr-weak lang.decl.linkage-multi-tu
// MODE: run
// FILES: aux/weaklib.c
#include <stdio.h>
int wv = 2;  /* strong definition overrides the weak one in weaklib.c */
extern int get_weak(void);
int main(void) {
  printf("%d %d\n", wv, get_weak());
  return 0;
}
