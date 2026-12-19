// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* i/n immediates, including a 64-bit constant needing movabs */
  long x = 0;
  __asm__ ("movabsq %1, %0" : "=r"(x) : "i"(1L << 40));
  __asm__ ("addq %1, %0" : "+r"(x) : "n"(5L));
  int y = 0;
  __asm__ ("movl %1, %0\n\tsubl %2, %0" : "=r"(y) : "n"(100), "i"(58));
  printf("%ld %d\n", x, y);
  return 0;
}
