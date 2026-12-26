// a05: a long asm operand is named at quad width by default (%rax): 64-bit
// adds on values that do not fit 32 bits.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  long l = 1000000000000L;
  __asm__ ("addq %1, %0" : "+r" (l) : "r" (1000000000000L));
  printf("%ld\n", l);              /* 2000000000000 */
  return 0;
}
