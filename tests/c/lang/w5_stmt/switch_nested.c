// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
int main(void) {
  int pairs = 0;
  for (int a = 0; a < 2; a++) {
    switch (a) {
    case 0:
      switch (1) {
      case 0:
        printf("bad\n");
        break;
      case 1:
        pairs++;
        break; /* binds to the inner switch */
      }
      pairs += 10; /* still runs after the inner switch */
      break;
    default:
      pairs += 100;
      break;
    }
  }
  printf("pairs=%d\n", pairs);
  return 0;
}
