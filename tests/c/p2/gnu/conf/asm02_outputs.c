// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
// MODE: run
int main(void) {
  int a = 0, b = 0;
  long l = 0;
  char c = 0;
  __asm__ volatile ("movl $5, %0\n\taddl $3, %0" : "=r"(a));
  __asm__ volatile ("movl $11, %0\n\tmovl $22, %1" : "=r"(a), "=r"(b));
  __asm__ volatile ("movq $100, %0" : "=r"(l));
  __asm__ volatile ("movb $7, %0" : "=q"(c));
  printf("%d %d %ld %d\n", a, b, l, (int)c);
  return 0;
}
