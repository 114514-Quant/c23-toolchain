// a08: a short asm operand is named at word width by default (%ax): incw
// wraps within 16 bits, twice from 0xfffe back to 0.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  unsigned short s = 0xfffe;
  __asm__ ("incw %w0" : "+r" (s));
  __asm__ ("incw %w0" : "+r" (s));
  printf("%u\n", s);               /* 0 */
  return 0;
}
