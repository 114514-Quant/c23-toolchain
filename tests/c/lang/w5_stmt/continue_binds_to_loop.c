// FEATURES: lang.stmt.break-continue lang.stmt.switch
// MODE: run
#include <stdio.h>
int main(void) {
  int sum = 0;
  for (int i = 0; i < 5; i++) {
    switch (i % 2) {
    case 0:
      sum += i;
      break;
    default:
      continue; /* continues the enclosing for, not the switch */
    }
    printf("kept=%d ", i);
  }
  printf("\nsum=%d\n", sum);
  return 0;
}
