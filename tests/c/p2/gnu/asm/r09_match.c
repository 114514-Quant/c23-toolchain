// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* matching constraint "0": the input shares the output's register */
  int x = 10;
  __asm__ ("addl %2, %0" : "=r"(x) : "0"(5), "r"(3));
  char c = 2;
  __asm__ ("addb %b1, %b0" : "=q"(c) : "0"(3));
  long l = 100;
  __asm__ ("addq %1, %0" : "=r"(l) : "0"(20L));
  printf("%d %d %ld\n", x, (int)c, l);
  return 0;
}
