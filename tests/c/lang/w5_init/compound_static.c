// FEATURES: lang.init.compound-literal lang.init.compound-literal-storage
// ORACLE: any
#include <stdio.h>
struct S { int a; };
static int *gp = (int[]){1, 2, 3};
static struct S *gsp = &(struct S){7};
int main(void) {
  struct S *sp = &(struct S){9};
  printf("%d %d %d %d\n", gp[2], gsp->a, sp->a, gp[0]);
  return 0;
}
