// FEATURES: lang.stmt.switch lang.stmt.while
// MODE: run
#include <stdio.h>
int main(void) {
  /* a loop inside a switch arm */
  int total = 0;
  switch (1) {
  case 1:
    for (int i = 1; i <= 4; i++)
      total += i;
    break;
  case 2:
    total = -1;
  }
  printf("total=%d\n", total);

  /* a switch inside a loop, driven by the loop variable */
  int seq = 0;
  for (int i = 0; i < 4; i++) {
    switch (i) {
    case 0:
    case 2:
      seq = seq * 10 + 1;
      break;
    default:
      seq = seq * 10 + 2;
    }
  }
  printf("seq=%d\n", seq);
  return 0;
}
