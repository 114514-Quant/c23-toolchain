// p2/fix/asmprint/asm_mods_kwb: inline-asm operand size modifiers %b0/%w0/%k0/%q0
//   must expand to width-correct register names (%b0 -> %al/%dil..., %k0 -> %eax,
//   %w0 -> %ax, %q0 -> %rax), so the emitted .s assembles with GNU as.
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  unsigned long v = 0xffUL;
  __asm__ ("incb %b0" : "+r"(v));
  __asm__ ("incw %w0" : "+r"(v));
  __asm__ ("incl %k0" : "+r"(v));
  __asm__ ("incq %q0" : "+r"(v));
  unsigned w = 0x100u;
  __asm__ ("addl $5, %k0" : "+r"(w));
  unsigned char by = 0x0f;
  __asm__ ("decb %b0" : "+r"(by));
  printf("%lx %x %x\n", v, w, by);
  return 0;
}
