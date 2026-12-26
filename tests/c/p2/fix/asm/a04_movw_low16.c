// a04: a word-sized asm move writes only the low 16 bits of the output
// register; the upper 16 bits of the int are preserved.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned int v = 0xaaaa0000;
  __asm__ ("movw %w1, %w0" : "+r" (v) : "r" (0xbeef));
  printf("%u\n", v);                 /* 0xaaaabeef = 2863316719 */
  return 0;
}
