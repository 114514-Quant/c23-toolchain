// p2/fix/asmprint/byte_regs: 8-bit and 16-bit GPR operands (including REX byte
//   registers spl/bpl/sil/dil and r8b..r15b) must print width-correct names,
//   so the emitted .s assembles with GNU as.
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  unsigned char lo = 0x12, hi = 0x34;
  unsigned v = (0x5a00u | lo) & 0xff5au;
  __asm__ ("movb %1, %0\n\t"
           "xorb $0xff, %b0"
           : "+r"(lo) : "r"(hi));
  unsigned short sw = 0x1234;
  __asm__ ("movw %1, %0\n\t"
           "subw $0x34, %w0"
           : "+r"(sw) : "r"((unsigned short)0x100));
  printf("%x %x %x\n", lo, sw, v);
  return 0;
}
