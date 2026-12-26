// a07: seven live register operands in one asm — the whole operand pool
// (rax, rcx, rdx, rsi, rdi, r8, r9) is in use at once.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  long a = 1, b = 2, c = 3, d = 4, e = 5, f = 6, s = 1;
  __asm__ ("addq %1, %0\n\taddq %2, %0\n\taddq %3, %0\n\taddq %4, %0\n\taddq %5, %0\n\taddq %6, %0"
           : "+r" (s) : "r" (a), "r" (b), "r" (c), "r" (d), "r" (e), "r" (f));
  printf("%ld\n", s);              /* 22 */
  return 0;
}
