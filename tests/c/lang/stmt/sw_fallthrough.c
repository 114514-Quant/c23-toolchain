// FEATURES: lang.stmt.switch lang.stmt.switch-fallthrough
// MODE: run
#include <stdio.h>
int main(void) {
  int acc = 0;
  switch (2) {
  case 1: acc += 1;
  case 2: acc += 2;
  case 3: acc += 4;
  case 4: acc += 8;
    break;
  case 5: acc += 16;
  }
  printf("acc=%d\n", acc);
  /* default in the middle: falls through like any case */
  acc = 0;
  switch (acc) {
  case 9: acc += 100; break;
  default: acc += 1;
  case 7: acc += 10;
  case 8: acc += 100; break;
  case 6: acc += 1000;
  }
  printf("acc=%d\n", acc);
  return 0;
}
