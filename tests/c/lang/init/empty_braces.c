// FEATURES: lang.init.empty-braces
// ORACLE: any
#include <stdio.h>
struct S { int a; char c; };
union U { int i; char c[4]; };
static int ga[3] = {};
static struct S gs = {};
int main(void) {
  int la[3] = {};
  struct S ls = {};
  union U lu = {};
  printf("%d %d %d %d\n", ga[0], ga[2], gs.a, gs.c);
  printf("%d %d %d %d %d\n", la[0], la[2], ls.a, ls.c, lu.i);
  return 0;
}
