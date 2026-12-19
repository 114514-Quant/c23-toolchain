/* r03: %bpl as the reg-field source (constraint "b") with a live %dl operand
   read later in the body; the repair must route through a byte register that
   is free at the instruction, not through %dl. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  unsigned char q = 120, b = 9, d = 30;
  __asm__ ("addb %1, %b0\n\taddb %b2, %b0"
           : "+Q"(q)          /* %al */
           : "b"(b), "d"(d)); /* %bpl, %dl */
  /* q = 120 + 9 + 30 */
  printf("%u\n", (unsigned)q);
  return 0;
}
