// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: any
// 6.3.1.3: signed to unsigned of same width: value modulo 2^N
#include <stdio.h>
#include <limits.h>
int main(void) {
  printf("%u\n", (unsigned)-1);
  printf("%u\n", (unsigned)-2);
  printf("%u\n", (unsigned)INT_MIN);
  printf("%lu\n", (unsigned long)-1L);
  printf("%u\n", 0u - 2u);
  return 0;
}
