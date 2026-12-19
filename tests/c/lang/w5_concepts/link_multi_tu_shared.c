// FEATURES: lang.decl.linkage-multi-tu
// FILES: aux/link_shared.c
// MODE: run
#include <stdio.h>
extern int shared;
int bump(int);
int main(void) {
  int r = bump(3);
  shared = shared + 1;
  printf("%d %d\n", shared, r);
  return 0;
}
