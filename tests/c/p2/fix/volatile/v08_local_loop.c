// v08: volatile locals in a loop: the loop condition re-reads the volatile
// every iteration and the body's stores must stay in memory in order.
// FEATURES: lang.type.qualifiers lang.expr.assign lang.expr.incdec libc.stdio.printf
// MODE: run
#include <stdio.h>
int main(void) {
  volatile int i = 0;
  volatile int sum = 0;
  while (i < 10) { sum = sum + i; i = i + 1; }
  printf("%d %d\n", i, sum);
  return 0;
}
