// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* "&": the output is written before the input is read, so it must not
     share a register with the input */
  long dst = 0, src = 7;
  __asm__ ("movq $1, %0\n\taddq %1, %0" : "=&r"(dst) : "r"(src));
  printf("%ld\n", dst);
  return 0;
}
