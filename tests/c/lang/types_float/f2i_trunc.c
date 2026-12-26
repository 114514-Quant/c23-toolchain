// FEATURES: lang.type.float-conv
// MODE: run
// float/double -> int truncation toward zero (C23 6.3.1.4)
#include <stdio.h>

int main(void) {
  printf("%d\n", (int)3.9f);
  printf("%d\n", (int)-3.9f);
  printf("%d\n", (int)0.5f);
  printf("%d\n", (int)-0.5f);
  printf("%d\n", (int)7.9);
  printf("%d\n", (int)-7.9);
  printf("%d\n", (int)0.999999f);
  printf("%d\n", (int)-0.999999f);
  printf("%ld\n", (long)1e9);
  printf("%ld\n", (long)-2.5e9);
  return 0;
}
