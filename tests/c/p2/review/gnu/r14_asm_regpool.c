// r14: six live register operands in one asm.  x86-64 has enough GPRs for this (GCC picks
// rax..rdi plus r8..r11); a five-register operand pool cannot allocate it.
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  int a = 1, b = 2, c = 3, d = 4, e = 5, s = 0;
  __asm__ ("movl %1, %0\n\taddl %2, %0\n\taddl %3, %0\n\taddl %4, %0\n\taddl %5, %0"
           : "=r" (s) : "r" (a), "r" (b), "r" (c), "r" (d), "r" (e));
  printf("%d\n", s);                /* 15 */
  return 0;
}
