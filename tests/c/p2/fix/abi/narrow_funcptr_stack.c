// p2/fix/abi/narrow_funcptr_stack: an indirect call passes a narrow integer
// argument on the stack (7th integer argument) with the same full 32-bit
// extension as a direct call (gcc 13 / clang fact standard).
// FEATURES: lang.expr.call lang.func.many-args
#include <stdio.h>
__asm__(".text\n"
        ".globl stk16\n"
        "stk16:\n\tmovl 8(%rsp), %eax\n\tret\n");
int main(void) {
  extern unsigned stk16(long a1, long a2, long a3, long a4, long a5, long a6,
                        unsigned short x);
  unsigned (*p)(long, long, long, long, long, long, unsigned short) = stk16;
  volatile unsigned short g = 0xD83D;
  printf("%#x\n", p(1, 2, 3, 4, 5, 6, g));
  return 0;
}
