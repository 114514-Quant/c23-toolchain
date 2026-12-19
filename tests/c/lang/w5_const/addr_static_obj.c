// FEATURES: lang.init.static-address
// Address constants: pointers to static storage objects (C23 6.6p9)
#include <stdio.h>
int g1 = 42;
int g2 = 7;
static int *p1 = &g1;
int main(void) {
  static int l1 = 11;
  static int *p2 = &l1;
  static int *p3 = &g2;
  printf("%d %d %d\n", *p1, *p2, *p3);
  printf("%d %d\n", p1 == &g1, p3 == &g2);
  return 0;
}
