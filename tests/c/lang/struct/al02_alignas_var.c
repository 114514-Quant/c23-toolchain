// FEATURES: lang.decl.alignas lang.decl.alignof lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

int main(void) {
  _Alignas(16) char buf[8];
  _Alignas(8) double d = 3.5;
  buf[0] = 'a'; buf[7] = 'z';
  unsigned long addr = (unsigned long)(void *)buf;
  printf("%d %d %d\n", buf[0], buf[7], (int)(addr % 16 == 0));
  printf("%d %d\n", (int)sizeof d, (int)(_Alignof(double) == 8));
  return 0;
}
