// FEATURES: lang.gnu.asm-extended lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  int a = 5;
  __asm__ ("addl $10, %0" : "+r"(a));
  int b = 100;
  __asm__ ("subl %1, %0" : "+r"(b) : "r"(58));
  long c = 7L;
  __asm__ ("imulq $6, %0" : "+r"(c));
  printf("%d %d %ld\n", a, b, c);
  return 0;
}
