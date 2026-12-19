// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: any
// 6.3.1.5: float to double to long double widening keeps the value
#include <stdio.h>
int main(void) {
  printf("%d\n", (double)1.5f == 1.5);
  printf("%d\n", (long double)0.5f == 0.5L);
  printf("%d\n", (double)0.1f == 0.1);
  printf("%d\n", (float)0.1 == 0.1f);
  printf("%d\n", (double)(float)0.2 == 0.2f);
  return 0;
}
