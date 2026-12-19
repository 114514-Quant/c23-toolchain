// FEATURES: lang.expr.const-expr lang.decl.storage-static
// Static storage initializers are constant expressions (C23 6.6p7)
#include <stdio.h>
static int i1 = 10 * 10;
static int i2 = 100 / 7;
static int i3 = 1 << 8;
static int i4 = 'z' - 'a';
static int i5 = sizeof(long);
static long l1 = 1L << 40;
static unsigned u1 = -1;
static char c1 = 'A' + 2;
int main(void) {
  printf("%d %d %d %d %d\n", i1, i2, i3, i4, i5);
  printf("%ld %lu %c\n", l1, u1, c1);
  return 0;
}
