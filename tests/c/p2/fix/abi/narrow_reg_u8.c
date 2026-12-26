// p2/fix/abi/narrow_reg_u8: an unsigned char argument passed in a register is
// zero-extended to the full 32-bit register (gcc 13 / clang fact standard;
// clang-compiled callees read the whole 32-bit value). dirty sets %rdi to all
// ones first, so a low-byte-only move would leave garbage in bits 8..31.
// FEATURES: lang.expr.call lang.type.int-conv
#include <stdio.h>
__asm__(".text\n"
        ".globl raw8\n"
        "raw8:\n\tmovl %edi, %eax\n\tret\n"
        ".globl dirty\n"
        "dirty:\n\tmovq $-1, %rdi\n\tret\n");
extern unsigned raw8(unsigned char x);
extern void dirty(void);
volatile unsigned char g = 0xC8;
int main(void) {
  dirty();
  printf("%#x\n", raw8(g));
  return 0;
}
