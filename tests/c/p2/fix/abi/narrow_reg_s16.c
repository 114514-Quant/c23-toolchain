// p2/fix/abi/narrow_reg_s16: a short argument passed in a register is
// sign-extended to the full 32-bit register (gcc 13 / clang fact standard).
// clean zeroes %rdi first, so a 16-bit-only move would leave 0 in bits 16..31.
// FEATURES: lang.expr.call lang.type.int-conv
#include <stdio.h>
__asm__(".text\n"
        ".globl raws16\n"
        "raws16:\n\tmovl %edi, %eax\n\tret\n"
        ".globl clean\n"
        "clean:\n\txorl %edi, %edi\n\tret\n");
extern unsigned raws16(short x);
extern void clean(void);
volatile short h = -3;
int main(void) {
  clean();
  printf("%#x\n", raws16(h));
  return 0;
}
