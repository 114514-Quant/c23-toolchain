// FEATURES: lang.init.empty-braces
// ORACLE: any
#include <stdio.h>
struct S { int a; double d; int *p; };
static int gs = {};
static int ga[3] = {};
static struct S gs2 = {};
int main(void) {
  int x = {};
  int a[3] = {};
  struct S s = {};
  printf("%d %d %d %d %d\n", gs, x, a[2], ga[1], s.a);
  printf("%d %d\n", gs2.a, s.p == 0);
  return 0;
}
