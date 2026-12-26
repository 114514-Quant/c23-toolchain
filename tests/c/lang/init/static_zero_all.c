// FEATURES: lang.init.scalar lang.init.zero-fill
#include <stdio.h>
struct S { int a; char b[4]; };
union U { int i; char c[4]; };
static int ia[5];
static struct S s;
static union U u;
static int *p;
static double d;
static char c;
int main(void) {
  printf("%d %d %d %d %d\n", ia[0], ia[4], s.a, s.b[0], u.i);
  printf("%d %d %d %d\n", p == 0, d == 0.0, c == 0, p == (void *)0);
  return 0;
}
