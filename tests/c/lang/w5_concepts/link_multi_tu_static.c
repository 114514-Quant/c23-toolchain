// FEATURES: lang.decl.storage-static lang.decl.linkage-multi-tu
// FILES: aux/link_static.c
// MODE: run
#include <stdio.h>
static int hidden = 1;
int read_main(void) { return hidden; }
int read_aux(void);
int main(void) {
  int a = read_main();
  int b = read_aux();
  printf("%d %d\n", a, b);
  return (a == 1 && b == 2) ? 0 : 1;
}
