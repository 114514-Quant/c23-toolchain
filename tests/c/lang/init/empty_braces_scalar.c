// FEATURES: lang.init.empty-braces
// ORACLE: none
// C23 scalar empty initializer (clang 15 rejects; C23 6.7.11 allows {} for any object)
#include <stdio.h>
static int gx = {};
static double gd = {};
int main(void) {
  int lx = {};
  double ld = {};
  printf("%d %d %d %d\n", gx, lx, (int)gd, (int)ld);
  return 0;
}
