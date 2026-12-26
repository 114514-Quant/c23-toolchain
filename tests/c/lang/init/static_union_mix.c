// FEATURES: lang.init.union lang.init.static-address
#include <stdio.h>
union Mix { long l; int i[2]; char c[8]; };
static union Mix m1 = {.l = 0x123456789abcdef0L};
static union Mix m2 = {.i = {11, 22}};
int main(void) {
  printf("%d %d\n", m2.i[0], m2.i[1]);
  printf("%lx %d\n", m1.l, (int)(unsigned char)m1.c[0]);
  return 0;
}
