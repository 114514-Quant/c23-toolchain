// FEATURES: lang.init.scalar lang.expr.const-expr lang.decl.storage-static
// ORACLE: any
#include <stdio.h>
static int a = 10 * 2 + 3;
int g = 1 + 2 * 3;
static long l = 1000000L * 1000;
static unsigned u = -1;
static char c = 'A' + 1;
static _Bool b = 3;
int main(void) {
  printf("%d %d %ld %u %d %d\n", a, g, l, u, c, b);
  return 0;
}
