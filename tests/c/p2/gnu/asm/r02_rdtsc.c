// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* rdtsc: low half in %rax, high half in %rdx */
  unsigned lo = 0, hi = 0;
  __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
  __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
  printf("%d\n", (lo != 0u || hi != 0u));
  return 0;
}
