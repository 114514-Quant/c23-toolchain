#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.if
// ORACLE: any
int main(void) {
  int x = 1;
  x = 2;
  if (x == 2) x = 3; else x = 4;
  printf("%d\n", x);
  return 0;
}
