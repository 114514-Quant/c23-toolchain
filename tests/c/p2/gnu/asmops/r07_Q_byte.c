// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* "Q": one of the four byte-addressable registers a/b/c/d */
  unsigned char d = 0, s = 0xA7;
  __asm__ ("movb %1, %0" : "=Q"(d) : "r"(s));
  unsigned char z = 0, x = 3, y = 4;
  /* three Q operands in one asm: three distinct a/b/c/d registers */
  __asm__ ("movb %1, %0\n\taddb %2, %0" : "=Q"(z) : "Q"(x), "Q"(y));
  unsigned char w = 5, t = 0xFF;
  __asm__ ("decb %b0" : "+Q"(w) : "Q"(t));
  printf("%u %u %u\n", (unsigned)d, (unsigned)z, (unsigned)w);
  return 0;
}
