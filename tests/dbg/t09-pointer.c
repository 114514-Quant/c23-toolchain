/* L3-DBG2-CG: pointers, pointer-to-pointer, qualified pointees. */
#include <stdio.h>
int g = 10;
int main(void) {
  int *p = &g;
  int **pp = &p;
  const char *cs = "xyz";
  int *const cp = p;
  volatile int vi = 3;
  g += vi;
  printf("%d %d %s %d\n", **pp, *cp, cs, g);
  return 0;
}
/* EXPECT: 13 13 xyz 13 */
