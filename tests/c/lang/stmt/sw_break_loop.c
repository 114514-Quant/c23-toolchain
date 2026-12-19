// FEATURES: lang.stmt.switch lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  /* break in a switch inside a loop leaves the switch only */
  int total = 0;
  for (int i = 0; i < 5; i++) {
    switch (i % 3) {
    case 0: total += 1; break;
    case 1: total += 10; break;
    default: total += 100; break;
    }
  }
  printf("total=%d\n", total);
  /* continue inside a switch inside a loop continues the loop */
  int printed = 0;
  for (int i = 0; i < 6; i++) {
    switch (i % 2) {
    case 0: continue;
    case 1: printed++; break;
    }
    printed += 10;
  }
  printf("printed=%d\n", printed);
  return 0;
}
