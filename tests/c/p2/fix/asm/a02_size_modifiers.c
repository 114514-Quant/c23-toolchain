// a02: the b/w/k/q modifiers force the register name width regardless of the
// operand type (here unsigned long): %b0 %w0 %k0 %q0.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned long v = 0x100;
  __asm__ ("incb %b0" : "+r" (v));   /* 0x101 */
  __asm__ ("incw %w0" : "+r" (v));   /* 0x102 */
  __asm__ ("incl %k0" : "+r" (v));   /* 0x103 */
  __asm__ ("incq %q0" : "+r" (v));   /* 0x104 */
  printf("%lu\n", v);                /* 260 */
  return 0;
}
