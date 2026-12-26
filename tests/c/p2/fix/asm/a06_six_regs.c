// a06: six live register operands in one asm (one read-modify-write output
// plus five inputs) — needs more than the classic five caller-saved operand
// registers, so the pool must reach r8.
// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  int a = 1, b = 2, c = 3, d = 4, e = 5, s = 0;
  __asm__ ("addl %1, %0\n\taddl %2, %0\n\taddl %3, %0\n\taddl %4, %0\n\taddl %5, %0"
           : "+r" (s) : "r" (a), "r" (b), "r" (c), "r" (d), "r" (e));
  printf("%d\n", s);               /* 15 */
  return 0;
}
