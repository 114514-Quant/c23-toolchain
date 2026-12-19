// p2/fix/abi/narrow_reg_bool: a _Bool argument passed in a register is
// zero-extended to the full 32-bit register (gcc 13 / clang fact standard).
// dirty sets %rdi to all ones first, so a low-byte-only move would leave
// 0xffffff01 in the register instead of 0x1.
// FEATURES: lang.type.bool lang.expr.call
#include <stdbool.h>
#include <stdio.h>
__asm__(".text\n"
        ".globl rawb\n"
        "rawb:\n\tmovl %edi, %eax\n\tret\n"
        ".globl dirty\n"
        "dirty:\n\tmovq $-1, %rdi\n\tret\n");
int main(void) {
  extern unsigned rawb(_Bool x);
  extern void dirty(void);
  volatile _Bool g = 1;
  dirty();
  printf("%#x\n", rawb(g));
  return 0;
}
