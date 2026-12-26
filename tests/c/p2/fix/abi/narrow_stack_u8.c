// p2/fix/abi/narrow_stack_u8: an unsigned char argument passed on the stack
// (7th integer argument) occupies a full 8-byte slot whose low 32 bits hold the
// zero-extended value (gcc 13 / clang fact standard). The assembly callee reads
// the low 32 bits of the first stack slot (at 8(%rsp) on function entry).
// FEATURES: lang.expr.call
#include <stdio.h>
__asm__(".text\n"
        ".globl stk8\n"
        "stk8:\n\tmovl 8(%rsp), %eax\n\tret\n");
int main(void) {
  extern unsigned stk8(long a1, long a2, long a3, long a4, long a5, long a6,
                       unsigned char x);
  volatile unsigned char g = 0xC8;
  printf("%#x\n", stk8(1, 2, 3, 4, 5, 6, g));
  return 0;
}
