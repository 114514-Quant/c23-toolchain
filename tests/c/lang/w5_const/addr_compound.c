// FEATURES: lang.init.compound-literal lang.init.static-address
// File-scope compound literals have static storage duration (C23 6.6p9)
#include <stdio.h>
static int *p1 = &(int){5};
static int *p2 = &(int){7};
int main(void) {
  printf("%d %d %d\n", *p1, *p2, p1 != p2);
  return 0;
}
