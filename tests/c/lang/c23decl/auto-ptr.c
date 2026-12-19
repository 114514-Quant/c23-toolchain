// FEATURES: lang.decl.auto
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int g = 7;
int main(void) {
  auto p = &g;
  auto q = p;
  *p = 8;
  printf("%d %d %d\n", g, *p, *q);
  return 0;
}
