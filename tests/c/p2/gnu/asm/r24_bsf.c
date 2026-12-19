// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  long x = 0x40, i = 0;
  __asm__ ("bsfq %1, %0" : "=r"(i) : "r"(x) : "cc");
  long z = 0;
  __asm__ ("bsrq %1, %0" : "=r"(z) : "r"(x) : "cc");
  printf("%ld %ld\n", i, z);
  return 0;
}
