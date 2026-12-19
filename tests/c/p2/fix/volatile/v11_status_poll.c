// v11: the classic device-poll pattern: the loop condition re-reads the
// volatile status register every iteration; a non-volatile read would spin
// forever after the optimizer hoisted the load.
// FEATURES: lang.type.qualifiers lang.expr.assign lang.expr.logical libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile int status;
volatile int ticks;
int main(void) {
  while (status == 0) {
    ticks = ticks + 1;
    if (ticks == 3) status = 1;
  }
  printf("s=%d t=%d\n", status, ticks);
  return 0;
}
