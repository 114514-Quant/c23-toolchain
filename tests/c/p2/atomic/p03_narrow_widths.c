// FEATURES: lang.atomic.builtins
// MODE: run
// _Atomic char/short wrap at their widths (char is signed).
#include <stdio.h>
int main(void) {
  _Atomic char c = 100;
  c += 100;
  _Atomic short s = 30000;
  s += 5000;
  printf("%d %d\n", c, s);
  return 0;
}
