// FEATURES: lang.lex.float-hex
// ORACLE: host
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)0x1p3);
  printf("%d\n", (int)0x1.8p1);
  printf("%d\n", (int)(0x1p-1 * 4));
  printf("%d\n", (int)0x.8p1);
  printf("%d\n", (int)0x10p0);
  printf("%d\n", 0x1p0 == 1.0);
  return 0;
}
