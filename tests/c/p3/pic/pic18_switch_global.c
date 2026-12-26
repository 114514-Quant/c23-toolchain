// FEATURES: lang.stmt.switch
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int mode = 2;
int main(void) {
  int r;
  switch (mode) {
    case 0: r = 100; break;
    case 1: r = 200; break;
    case 2: r = 3 * 100; break;
    case 3: r = 400; break;
    default: r = -1;
  }
  printf("%d\n", r);
  mode = 9;
  switch (mode) {
    case 0: r = 1; break;
    case 2: r = 2; break;
    default: r = 77;
  }
  printf("%d\n", r);
  return 0;
}
