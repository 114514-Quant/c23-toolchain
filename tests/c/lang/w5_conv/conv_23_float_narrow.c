// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: any
// 6.3.1.5: double to float narrowing rounds
#include <stdio.h>
int main(void) {
  printf("%d\n", (float)0.1 == 0.1f);
  printf("%d\n", (double)(float)0.1 == 0.1);
  printf("%d\n", (double)(float)2147483647 == 2147483648.0);
  printf("%d\n", (float)1.0 / 3 == 1.0f / 3.0f);
  return 0;
}
