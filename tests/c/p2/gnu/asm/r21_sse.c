// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* "x" constraint: SSE register operands */
  double d = 1.5;
  __asm__ ("addsd %1, %0" : "+x"(d) : "x"(2.25));
  float f = 1.5f;
  __asm__ ("addss %1, %0" : "+x"(f) : "x"(2.5f));
  /* print scaled integers: 3.75 -> 375, 4.0 -> 400 */
  printf("%d %d\n", (int)(d * 100.0), (int)(f * 100.0f));
  return 0;
}
