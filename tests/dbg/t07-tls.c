/* L3-DBG2-CG: thread-local variables get TLS location expressions. */
#include <stdio.h>
_Thread_local int tl = 7;
static _Thread_local int stl = 9;
int main(void) {
  tl++;
  stl += 2;
  printf("%d %d\n", tl, stl);
  return 0;
}
/* EXPECT: 8 11 */
