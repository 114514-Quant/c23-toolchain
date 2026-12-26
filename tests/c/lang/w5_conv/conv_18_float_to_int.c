// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: any
// 6.3.1.4: real floating to integer: fractional part discarded (toward zero)
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)3.9);
  printf("%d\n", (int)-3.9);
  printf("%d\n", (int)3.9f);
  printf("%d\n", (int)0.5);
  printf("%d\n", (int)-0.5);
  printf("%d\n", (int)1000000.0);
  printf("%ld\n", (long)2.5e9);
  return 0;
}
