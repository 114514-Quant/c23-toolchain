// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 7;
  switch (x) {
  case 1:
  case 2:
  case 3:
    printf("small\n");
    break;
  default:
    printf("unmatched\n");
    break;
  }
  switch (x) { /* no default: statement is skipped entirely */
  case 1:
    printf("one\n");
    break;
  }
  printf("after=%d\n", x);
  return 0;
}
