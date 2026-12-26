/* L3-DBG2-CG: a stack-realigned frame (_Alignas(32)) keeps every local
   debuggable; locations hang off the realignment base register. */
#include <stdio.h>
int main(void) {
  _Alignas(32) char buf[40];
  int local = 7;
  for (int i = 0; i < 40; i++)
    buf[i] = (char)(i & 7);
  printf("%d %d %d\n", buf[0] + buf[39], local, (int)sizeof buf);
  return 0;
}
/* EXPECT: 7 7 40 */
