/* L3-DBG2-CG: compiled twice (-O0 and -O2).  At -O2 the promoted locals
   stay in the debug info but carry no location (optimized out), and the
   program still prints the right values. */
#include <stdio.h>
int g = 3;
int main(void) {
  int a = g + 1;
  int b = a * 2;
  int c = a + b;
  printf("%d %d %d\n", a, b, c);
  return 0;
}
/* EXPECT: 4 8 12 */
