// FEATURES: lang.gnu.asm-extended
// MODE: run
// %a on a register operand prints (%reg): the template loads the
// address into the register operand and %a dereferences it, exactly
// as gcc 13 does for movl with a (%rax) memory operand.
#include <stdio.h>
static int g = 42;
int main(void) {
  int x = 0;
  int *p = &g;
  __asm__ ("movl %" "a1, %0" : "=r"(x) : "r"(p));
  printf("%d\n", x == 42);
  return 0;
}
