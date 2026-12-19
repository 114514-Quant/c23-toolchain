/* r08: the repair inside a loop body — the live asm operand (%cl) stays live
   around the back edge, so the fixed-register liveness must see it across
   iterations. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  unsigned acc = 0;
  unsigned char k = 1;
  for (int i = 1; i <= 4; i++) {
    unsigned char t = (unsigned char)i;
    __asm__ ("addb %b2, %b0\n\taddb %b1, %b0"
             : "+Q"(t)          /* %al */
             : "c"(k), "S"(i)); /* %cl live across the loop, %sil */
    acc += t; /* t = 2i + k */
  }
  /* 3 + 5 + 7 + 9 */
  printf("%u\n", acc);
  return 0;
}
