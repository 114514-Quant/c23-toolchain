// FEATURES: lang.type.double-arith
// MODE: run
// ORACLE: any
// 6.3.1.8: double arithmetic
#include <stdio.h>
int main(void) {
  printf("%zu\n", sizeof(1.5 + 2));
  printf("%zu\n", sizeof(1.5f + 2.0));
  printf("%zu\n", sizeof(2 + 1.5));
  printf("%d\n", (int)(1.5 + 2 == 3.5));
  printf("%d\n", (int)(3L * 1.5 == 4.5));
  printf("%d\n", 1u + 0.5 == 1.5);
  return 0;
}
