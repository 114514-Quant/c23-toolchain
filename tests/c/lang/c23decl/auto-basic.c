// FEATURES: lang.decl.auto
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  auto i = 5;
  auto c = 'A';
  auto u = 10u;
  auto l = 4000000000L;
  auto d = 1.5;
  printf("%d %d %u %ld %d\n", i, c, u, l, (int)(d * 2));
  return 0;
}
