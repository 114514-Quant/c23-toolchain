// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* Q operands mixed with r and fixed-register operands in one asm.
     The byte add takes its source from a Q operand (always a/b/c/d, so no
     reg-field byte hazard); the r operand feeds the 32-bit add instead.
     Byte instructions need the %b modifier on 32-bit-typed operands. */
  unsigned q = 10, r = 20, a = 1, b = 2, d = 0;
  __asm__ ("addb %b3, %b0\n\taddl %2, %1"
           : "+Q"(q), "+a"(d)
           : "r"(r), "Q"(a), "c"(b));
  /* q = 10 + 1 = 11; d = 0 + 20 = 20 */
  printf("%u %u\n", q, d);
  return 0;
}
