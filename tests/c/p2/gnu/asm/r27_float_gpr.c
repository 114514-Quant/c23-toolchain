// MODE: run
// FEATURES: lang.gnu.asm-constraints
// A double in a GPR-class constraint ("=r") is punned through a 64-bit scratch
// slot; gcc 13 accepts "r" for doubles.
#include <stdio.h>
int main(void) {
  double d = 1.5, o = 0.0;
  __asm__ ("movq %1, %0" : "=r"(o) : "r"(d));
  /* print scaled integers: 1.5 -> 15 */
  printf("%d\n", (int)(o * 10.0));
  return 0;
}
