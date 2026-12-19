// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int g = 5;
int main(void) {
  /* a "+m" operand on a global renders as sym(%rip) */
  __asm__ ("addl $1, %0" : "+m"(g));
  __asm__ ("addl $2, %0" : "+m"(g));
  printf("%d\n", g);
  return 0;
}
