// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* a loop inside one asm statement, flags clobbered each iteration */
  long n = 5, s = 0;
  __asm__ volatile ("1:\n\taddq %1, %0\n\tdecq %1\n\tjnz 1b"
                    : "+r"(s), "+r"(n) :: "cc");
  printf("%ld %ld\n", s, n);
  return 0;
}
