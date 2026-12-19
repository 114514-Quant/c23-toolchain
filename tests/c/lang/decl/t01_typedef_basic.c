// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int count;
typedef unsigned long ulong_p;
int main(void) {
  count c = 10;
  count d = 32;
  ulong_p u = 1000000UL;
  c = c + d;
  printf("%d %d %lu\n", c, d, u);
  return 0;
}
