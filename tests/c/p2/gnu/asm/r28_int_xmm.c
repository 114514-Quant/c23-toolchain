// MODE: run
// FEATURES: lang.gnu.asm-constraints
// An int in the "x" (xmm) constraint is punned through a 32-bit scratch slot;
// gcc 13 accepts "x" for integers.
#include <stdio.h>
int main(void) {
  int i = 42, o = 0;
  __asm__ ("movd %1, %0" : "=x"(o) : "r"(i));
  printf("%d\n", o);
  return 0;
}
