// FEATURES: lang.gnu.asm-extended
// MODE: run
// The p constraint takes an rvalue whose VALUE is a valid memory
// address: a pointer variable is loaded into a register (the pointer
// itself is not touched), and a link-time address constant folds like
// an i operand.  Matches gcc 13 (movl (%rax), %eax / movl tab+8(%rip), %eax).
#include <stdio.h>
static int arr[4] = {1, 2, 3, 4};
int main(void) {
  int target = 0;
  int *q = &target;
  __asm__ ("movl %1, %" "a0" : : "p"(q), "r"(77) : "memory");
  int ok1 = (target == 77 && q == &target);
  int i = 2;
  int w = 0;
  __asm__ ("movl %" "a1, %0" : "=r"(w) : "p"(&arr[i]));
  int ok2 = (w == 3);
  printf("%d %d\n", ok1, ok2);
  return 0;
}
