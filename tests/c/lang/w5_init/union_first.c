// FEATURES: lang.init.union
// ORACLE: any
#include <stdio.h>
union U { int i; char c[4]; };
static union U gu = {0x41424344};
int main(void) {
  union U u = {65};
  printf("%d %d %d\n", u.i, u.c[0], gu.c[0]);
  return 0;
}
