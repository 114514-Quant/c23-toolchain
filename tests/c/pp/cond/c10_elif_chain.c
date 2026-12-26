// FEATURES: pp.elif
// ORACLE: any
#define N 2
#include <stdio.h>
int main(void) {
#if N == 1
  printf("one\n");
#elif N == 2
  printf("two\n");
#elif N == 3
  printf("three\n");
#else
  printf("other\n");
#endif
  return 0;
}
