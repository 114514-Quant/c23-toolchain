// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  /* spinlock acquire with xchg, release with a plain store, pause in between */
  long lock = 0, got = 1;
  __asm__ volatile ("xchgq %0, %1" : "+r"(got), "+m"(lock) :: "memory");
  int acquired = (got == 0);
  __asm__ volatile ("pause");
  __asm__ volatile ("movq $0, %0" : "+m"(lock) :: "memory");
  printf("%d %ld\n", acquired, lock);
  return 0;
}
