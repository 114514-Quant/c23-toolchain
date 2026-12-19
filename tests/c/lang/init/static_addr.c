// FEATURES: lang.init.static-address lang.decl.storage-static
#include <stdio.h>
int gv = 5;
static int sv = 7;
int *gp = &gv;
static int *sp = &sv;
int main(void) {
  *gp += 1;
  printf("%d %d %d\n", *gp, *sp, gp == &gv);
  return 0;
}
