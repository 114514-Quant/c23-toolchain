// FEATURES: lang.expr.const-expr lang.init.scalar
#include <stdio.h>
static int x = 1 ? 2 : 3;
static int y = (5 > 3) ? 10 : 20;
static int z = 'a' * 2;
static int w = (int)3.9;
static int v = sizeof(double) == 8 ? 100 : 200;
static long big = (long)1 << 40;
int main(void) {
  printf("%d %d %d %d %d\n", x, y, z, w, v);
  printf("%ld\n", big);
  return 0;
}
