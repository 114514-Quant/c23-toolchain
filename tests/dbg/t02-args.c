/* L3-DBG2-CG: parameters are DW_TAG_formal_parameter with locations. */
#include <stdio.h>
static int add3(int a, int b, long c) {
  int r = a + b + (int)c;
  return r;
}
static double mix(double x, int n) {
  double r = x * n;
  return r;
}
int main(void) {
  printf("%d %.1f\n", add3(1, 2, 30L), mix(1.5, 4));
  return 0;
}
/* EXPECT: 33 6.0 */
