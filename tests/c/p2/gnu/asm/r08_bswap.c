// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  unsigned x = 0x11223344u;
  __asm__ ("bswapl %0" : "+r"(x));
  unsigned long y = 0x00000000000000ffUL;
  __asm__ ("bswapq %0" : "+r"(y));
  printf("%x %lx\n", x, y);
  return 0;
}
