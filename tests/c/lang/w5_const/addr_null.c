// FEATURES: lang.expr.cond-pointer-types lang.init.static-address
// Null pointer constants as address constants
#include <stdio.h>
static int *p1 = 0;
static int *p2 = (int *)0;
static void *p3 = 0;
static int *p4 = (void *)0;
static int *p5 = 1 ? 0 : (int *)0;
int main(void) {
  printf("%d %d %d %d %d\n", p1 == 0, p2 == 0, p3 == 0, p4 == 0, p5 == 0);
  return 0;
}
