// FEATURES: lang.stmt.switch-fallthrough
// MODE: run
#include <stdio.h>
int main(void) {
  int total = 0;
  switch (2) {
  case 1:
    total += 1; /* fall through */
  case 2:
    total += 2; /* fall through */
  case 3:
    total += 4;
    break;
  case 4:
    total += 8;
    break;
  }
  printf("n=%d\n", total);
  return 0;
}
