// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* volatile asm with a loop: side effects must not be reordered or removed */
  int acc = 0, n = 3;
  __asm__ volatile ("1:\n\taddl $10, %0\n\tsubl $1, %1\n\tjnz 1b"
                    : "+r"(acc), "+r"(n));
  int mem = 0;
  __asm__ volatile ("movl $7, %0" : "+m"(mem));
  printf("%d %d %d\n", acc, n, mem);
  return 0;
}
