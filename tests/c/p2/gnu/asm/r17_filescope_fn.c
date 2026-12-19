// MODE: run
// FEATURES: lang.gnu.asm-basic
#include <stdio.h>
/* file-scope asm defines a whole function */
__asm__ (".text\n.globl iadd3\niadd3:\n  leal (%rdi,%rsi), %eax\n  addl %edx, %eax\n  ret\n");
int iadd3(int, int, int);
int main(void) {
  printf("%d\n", iadd3(20, 2, 20));
  return 0;
}
