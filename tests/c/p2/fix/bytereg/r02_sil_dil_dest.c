/* r02: same repair shape with %dil as the reg-field source (constraint "D")
   and a live %cl operand read later in the body. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  unsigned char q = 50, d = 7, c = 200;
  __asm__ ("addb %1, %b0\n\taddb %b2, %b0"
           : "+Q"(q)          /* %al */
           : "D"(d), "c"(c)); /* %dil, %cl */
  /* q = 50 + 7 + 200 = 257, truncated to 8 bits */
  printf("%u\n", (unsigned)q);
  return 0;
}
