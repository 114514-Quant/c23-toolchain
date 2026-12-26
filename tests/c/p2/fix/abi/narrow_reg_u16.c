// p2/fix/abi/narrow_reg_u16: an unsigned short argument passed in a register is
// zero-extended to the full 32-bit register (gcc 13 / clang fact standard;
// clang-compiled callees read the whole 32-bit value). dirty sets %rdi to all
// ones first, so a 16-bit-only move would leave 0xffff in bits 16..31.
// FEATURES: lang.expr.call lang.type.int-conv
#include <stdio.h>
__asm__(".text\n"
        ".globl raw16\n"
        "raw16:\n\tmovl %edi, %eax\n\tret\n"
        ".globl dirty\n"
        "dirty:\n\tmovq $-1, %rdi\n\tret\n");
extern unsigned raw16(unsigned short x);
extern void dirty(void);
volatile unsigned short g = 0xD83D;
int main(void) {
  dirty();
  printf("%#x\n", raw16(g));
  return 0;
}
