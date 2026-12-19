// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  long r = 0;
  __asm__ volatile ("movq $9, %%rcx\n\tmovq %%rcx, %0" : "=r"(r) :: "rcx", "cc");
  long r2 = 0;
  __asm__ volatile ("movq $11, %%r8\n\tmovq %%r8, %0" : "=r"(r2) :: "r8");
  int g = 1;
  __asm__ volatile ("movl $5, %0" : "+m"(g) :: "memory");
  printf("%ld %ld %d\n", r, r2, g);
  return 0;
}
