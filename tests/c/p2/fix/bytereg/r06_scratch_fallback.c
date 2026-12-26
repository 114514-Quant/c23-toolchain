/* r06: every byte register (al/cl/bl) holds a live asm operand when the repair
   of `addb %sil, %dl` runs, so there is no free byte-safe scratch register.
   The repair must save one operand register with push/pop around the copy
   instead of silently clobbering it. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  unsigned char q = 1, a = 2, c = 3, b = 4, s = 5;
  __asm__ ("addb %4, %b0\n\taddb %b1, %b0\n\taddb %b2, %b0\n\taddb %b3, %b0"
           : "+d"(q)                     /* %dl */
           : "a"(a), "c"(c), "b"(b), "S"(s));
  /* q = 1 + 5 + 2 + 3 + 4 */
  printf("%u\n", (unsigned)q);
  return 0;
}
