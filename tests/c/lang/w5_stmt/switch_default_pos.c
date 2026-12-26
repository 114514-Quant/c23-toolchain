// FEATURES: lang.stmt.switch-fallthrough
// MODE: run
#include <stdio.h>
int main(void) {
  for (int i = 0; i < 4; i++) {
    switch (i) {
    case 0:
      printf("0");
      break;
    default: /* default in the middle of the case list */
      printf("d");
      break;
    case 2:
      printf("2");
      break;
    }
    printf("|");
  }
  printf("\n");
  return 0;
}
