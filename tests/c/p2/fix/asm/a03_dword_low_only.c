// a03: a byte-sized asm add on an int operand must only touch the low byte:
// the upper 24 bits of the register survive (gcc: addb %al, %al keeps eax's
// high bytes).
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned int v = 0x12345600;
  __asm__ ("addb $0xff, %b0" : "+r" (v));  /* low byte 0x00 -> 0xff */
  printf("%u\n", v);                       /* 0x123456ff = 305420031 */
  return 0;
}
