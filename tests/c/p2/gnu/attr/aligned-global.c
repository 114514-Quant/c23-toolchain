// FEATURES: lang.gnu.attr-aligned lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((aligned(64))) int g1 = 11;
__attribute__((aligned(32))) char g2;
int main(void) {
  unsigned long a1 = (unsigned long)&g1, a2 = (unsigned long)&g2;
  printf("%d %d %d\n", g1, (int)(a1 % 64 == 0), (int)(a2 % 32 == 0));
  return 0;
}
