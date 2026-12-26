/* r01: the byte-reg-field repair must not pick a byte-safe register that still
   holds a live inline-asm operand.  %sil is the reg-field source of an addb
   whose destination is %al, and %cl holds an asm operand that a later
   instruction of the same asm body still reads.  The repair used to route the
   copy through %cl (the first byte register that merely looked free) and
   clobbered it. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  unsigned char q = 100, s = 3, c = 10;
  __asm__ ("addb %1, %b0\n\taddb %b2, %b0"
           : "+Q"(q)          /* %al */
           : "S"(s), "c"(c)); /* %sil, %cl (read after the addb) */
  /* q = 100 + 3 + 10 */
  printf("%u\n", (unsigned)q);
  return 0;
}
