// FEATURES: lang.lex.float-dec lang.type.float-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d\n", 0x1p52 + 1.0 == 0x1p52, 0x1p52 + 0.5 == 0x1p52);
  printf("%d %d\n", 0x1p52 + 2.0 != 0x1p52, 0x1p53 + 1.0 == 0x1p53);
  printf("%d %d\n", 0.1 + 0.2 > 0.3, 0.1 + 0.2 == 0.3);
  printf("%d\n", (int)(0x1p53 / 0x1p49));
  return 0;
}
