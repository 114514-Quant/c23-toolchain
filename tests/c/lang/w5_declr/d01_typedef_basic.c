// FEATURES: lang.decl.typedef
// ORACLE: any
#include <stdio.h>
typedef int count;
typedef unsigned long u64;
int main(void) {
  count c = 40;
  c += 2;
  u64 u = 100000UL;
  printf("%d %lu\n", c, u);
  return 0;
}
