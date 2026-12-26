// FEATURES: lang.std.c23-mode lang.lex.digit-sep lang.lex.float-dec
// ORACLE: any
// C23: digit separators in floating constants
#include <stdio.h>
int main(void) {
  printf("%d %d\n", (int)(1'000.5), 1'000.5 == 1000.5);
  printf("%d %d\n", 1e1'0 == 1e10, (int)(0x1'0p2));
  printf("%d\n", 0x1.0'1p0 == 0x1.01p0);
  return 0;
}
