// FEATURES: lang.decl.attr-std lang.stmt.switch-fallthrough
// MODE: run
// C23 6.7.13 + 6.8.5.3: [[fallthrough]] on a null statement before a case label.
// ORACLE: any
#include <stdio.h>
int classify(int n) {
  int r = 0;
  switch (n) {
    case 1: r += 1; [[fallthrough]];
    case 2: r += 2; [[fallthrough]];
    case 3: r += 4; break;
    default: r += 8; break;
  }
  return r;
}
int main(void) {
  printf("%d %d %d %d\n", classify(1), classify(2), classify(3), classify(9));
  return 0;
}
