#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.switch
// ORACLE: any
int main(void) {
  int k = 2;
  int r = 0;
  switch (k) {
    case 1: r = 10; break;
    case 2: r = 20; break;
    default: r = 30;
  }
  printf("%d\n", r);
  return 0;
}
