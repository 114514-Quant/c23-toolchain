// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* operand size modifiers %b %w %k %q */
  unsigned long v = 0xffUL;
  __asm__ ("incb %b0" : "+r"(v));
  __asm__ ("incw %w0" : "+r"(v));
  __asm__ ("incl %k0" : "+r"(v));
  __asm__ ("incq %q0" : "+r"(v));
  printf("%lx\n", v);
  return 0;
}
