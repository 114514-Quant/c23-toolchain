// FEATURES: lang.gnu.asm-basic
// MODE: run
#include <stdio.h>

int g = 0;

int main(void) {
  __asm__ ("nop");
  __asm__ volatile ("nop\n\tnop");
  /* basic asm can touch a C global by name (static, non-PIE) */
  __asm__ ("movl $42, g\n\t");
  printf("%d\n", g);
  return 0;
}
