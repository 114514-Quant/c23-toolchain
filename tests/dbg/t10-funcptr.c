/* L3-DBG2-CG: function pointer variables (subroutine_type DIEs). */
#include <stdio.h>
static int inc(int x) { return x + 1; }
static int dbl(int x) { return x * 2; }
int main(void) {
  int (*fp)(int) = inc;
  int r = fp(41) + dbl(5);
  printf("%d\n", r);
  return 0;
}
/* EXPECT: 52 */
