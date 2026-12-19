// p2/fix/abi/narrow_stack_u16: an unsigned short argument passed on the stack
// (7th integer argument) occupies a full 8-byte slot whose low 32 bits hold the
// zero-extended value (gcc 13 / clang fact standard).
// FEATURES: lang.expr.call lang.func.many-args
#include <stdio.h>
__asm__(".text\n"
        ".globl stk16\n"
        "stk16:\n\tmovl 8(%rsp), %eax\n\tret\n");
int main(void) {
  extern unsigned stk16(long a1, long a2, long a3, long a4, long a5, long a6,
                        unsigned short x);
  volatile unsigned short g = 0xD83D;
  printf("%#x\n", stk16(1, 2, 3, 4, 5, 6, g));
  return 0;
}
