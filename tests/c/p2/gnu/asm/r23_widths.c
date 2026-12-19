// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* 8/16/32/64-bit operands: loads zero-extend, stores truncate */
  char c = 0;
  __asm__ ("movb %1, %b0" : "=q"(c) : "r"((char)7));
  short s = 0;
  __asm__ ("movw %1, %w0" : "=r"(s) : "r"((short)300));
  int i = 0;
  __asm__ ("movl %1, %k0" : "=r"(i) : "r"(100000));
  long l = 0;
  __asm__ ("movq %1, %q0" : "=r"(l) : "r"(1234567890123L));
  printf("%d %d %d %ld\n", (int)c, (int)s, i, l);
  return 0;
}
