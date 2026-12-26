// FEATURES: lang.decl.typeof
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  int x = 5;
  typeof(x) y = x * 2;
  typeof(int) z = 3;
  typeof(1L) big = 4000000000L;
  printf("%d %d %ld\n", y, z, (long)big);
  return 0;
}
