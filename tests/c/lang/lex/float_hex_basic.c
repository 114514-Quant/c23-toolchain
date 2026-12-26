// FEATURES: lang.lex.float-hex
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 0x1p4 == 16.0, 0x1.8p3 == 12.0, 0x1p-3 == 0.125);
  printf("%d %d %d\n", 0x1P4 == 16.0, 0x10p2 == 64.0, 0x1p+2 == 4.0);
  printf("%d %d %d\n", 0x.8p1 == 1.0, 0x2p1 == 4.0, 0x1p-1 == 0.5);
  printf("%d %d\n", (int)0x1p10, (int)(0x1p20 / 1024));
  return 0;
}
