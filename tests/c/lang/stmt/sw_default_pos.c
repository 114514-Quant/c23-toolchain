// FEATURES: lang.stmt.switch lang.stmt.switch-fallthrough
// MODE: run
#include <stdio.h>
int main(void) {
  /* default first */
  switch (5) {
  default: printf("d");
  case 1: printf("1");
  case 2: printf("2\n");
  }
  /* default between cases */
  switch (0) {
  case 1: printf("x\n"); break;
  default: printf("def\n"); break;
  case 2: printf("y\n");
  }
  /* no default, no match: nothing runs */
  int seen = 0;
  switch (42) {
  case 1: seen |= 1;
  case 2: seen |= 2;
  }
  printf("seen=%d\n", seen);
  return 0;
}
