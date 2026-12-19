/* r04: the repair under register pressure — eight live ints across the asm
   (volatile base keeps them from folding at -O2) plus asm operands in
   %rax/%rcx/%rdx force the "r" source into %rsi, so the reg-field hazard fires
   while %cl and %dl are busy. */
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  volatile int base = 0;
  int p0 = base + 1, p1 = base + 2, p2 = base + 3, p3 = base + 4;
  int p4 = base + 5, p5 = base + 6, p6 = base + 7, p7 = base + 8;
  unsigned char q = 200, s = 60, c = 5, d = 7;
  __asm__ ("addb %3, %b0\n\taddb %b1, %b0\n\taddb %b2, %b0"
           : "+Q"(q)                     /* %al */
           : "c"(c), "d"(d), "r"(s));    /* %cl, %dl, "r" -> %sil */
  int sum = p0 + p1 + p2 + p3 + p4 + p5 + p6 + p7;
  /* q = 200 + 60 + 5 + 7 = 272 -> 16; sum = 36; 16 + 36 = 52 */
  printf("%u %u\n", (unsigned)q, (unsigned)(unsigned char)(q + sum));
  return 0;
}
