// FEATURES: lang.gnu.attr-misc lang.stmt.switch-fallthrough
// MODE: run
#include <stdio.h>

int classify(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r += 10;
    __attribute__((fallthrough));
  case 2:
    r += 100;
    break;
  default:
    r = 7;
    break;
  }
  return r;
}

int main(void) {
  printf("%d\n", classify(1));
  printf("%d\n", classify(2));
  printf("%d\n", classify(9));
  return 0;
}
