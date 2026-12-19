// MODE: run
// FEATURES: lang.gnu.asm-constraints
// "Z" is a legal x86-64 constraint (32-bit zero-extending immediate, like "i");
// gcc 13 accepts it.
#include <stdio.h>
int main(void) {
  int x = 0;
  __asm__ ("addl %1, %0" : "+r"(x) : "Z"(5));
  printf("%d\n", x);
  return 0;
}
