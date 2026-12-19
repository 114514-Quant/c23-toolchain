// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* clobbered caller-saved registers the template itself uses */
  long a = 20, b = 22, r = 0;
  __asm__ volatile ("movq %1, %%r8\n\tmovq %2, %%r9\n\taddq %%r8, %%r9\n\tmovq %%r9, %0"
                    : "=r"(r) : "r"(a), "r"(b) : "r8", "r9", "cc");
  long s = 0;
  __asm__ volatile ("movq $3, %%r10\n\tmovq $4, %%r11\n\timulq %%r10, %%r11\n\tmovq %%r11, %0"
                    : "=r"(s) :: "r10", "r11", "cc");
  printf("%ld %ld\n", r, s);
  return 0;
}
