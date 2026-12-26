// FEATURES: lang.init.scalar lang.decl.storage-static
// ORACLE: any
#include <stdio.h>
static int a = 5;
static char c = 'A';
static unsigned u = 7;
static long l = 123456789L;
static int *p = &a;
int main(void) {
  printf("%d %c %u %ld %d\n", a, c, u, l, *p);
  return 0;
}
