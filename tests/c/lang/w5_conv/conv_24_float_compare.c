// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: any
// 6.3.1.8: integer operands convert to the floating type in comparisons
#include <stdio.h>
int main(void) {
  printf("%d\n", 1 == 1.0);
  printf("%d\n", 16777217 == 16777216.0f);
  printf("%d\n", 16777219 == 16777220.0f);
  printf("%d\n", 3 == 3.5);
  printf("%d\n", -1 < 0.5);
  return 0;
}
