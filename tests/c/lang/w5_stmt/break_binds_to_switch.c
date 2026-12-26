// FEATURES: lang.stmt.break-continue lang.stmt.switch
// MODE: run
#include <stdio.h>
int main(void) {
  for (int i = 0; i < 3; i++) {
    switch (i) {
    case 0:
      printf("zero ");
      break; /* exits the switch only, not the for */
    case 1:
      printf("one ");
      break;
    default:
      printf("many ");
      break;
    }
    printf("after=%d\n", i);
  }
  return 0;
}
