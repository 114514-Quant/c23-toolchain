// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* 128-bit unsigned multiply: result in %rax:%rdx */
  long lo = 1000000L, hi = 0;
  __asm__ ("mulq %2" : "+a"(lo), "=d"(hi) : "r"(1234L));
  /* unsigned divide: quotient in %rax, remainder in %rdx */
  long q = 1000L, rem = 0;
  __asm__ ("divq %2" : "+a"(q), "+d"(rem) : "r"(7L));
  printf("%ld %ld %ld %ld\n", lo, hi, q, rem);
  return 0;
}
