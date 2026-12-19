/* r07: two asm statements in a row, each with a reg-field byte hazard, with
   the result of the first feeding the second. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  unsigned char x = 10, y = 20, z = 2;
  __asm__ ("addb %1, %b0\n\taddb %b2, %b0"
           : "+Q"(x)          /* %al */
           : "S"(y), "c"(z)); /* %sil, %cl */
  __asm__ ("subb %1, %b0"
           : "+Q"(x)          /* %al */
           : "D"(z));         /* %dil */
  /* x = 10 + 20 + 2 - 2 */
  printf("%u\n", (unsigned)x);
  return 0;
}
