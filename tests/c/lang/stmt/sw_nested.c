// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
int main(void) {
  int hits = 0;
  for (int i = 0; i < 3; i++) {
    switch (i) {
    case 0:
      switch (i + 1) {
      case 0: hits += 1; break;
      case 1: hits += 2; break;
      default: hits += 4; break;
      }
      break;
    case 1:
      switch (i - 1) {
      case 0: hits += 10; break;
      default: hits += 20; break;
      }
      /* fallthrough into case 2 */
    case 2:
      hits += 100;
      break;
    }
  }
  printf("hits=%d\n", hits);
  return 0;
}
