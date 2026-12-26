// v07: a static volatile counter updated in a loop: the SSA promotion must not
// move the counter into a register, otherwise the final read would see a stale
// value if the loop were interrupted between iterations.
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
static volatile int count;
int main(void) {
  for (int i = 0; i < 5; i++) count = count + 1;
  int a = count;
  int b = count;
  printf("%d %d\n", a, b);
  return 0;
}
