// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: any
// 6.3.1.4: real floating to unsigned integer
#include <stdio.h>
int main(void) {
  printf("%u\n", (unsigned)4.2e9);
  printf("%u\n", (unsigned)2.5);
  printf("%u\n", (unsigned)-0.5);
  printf("%lu\n", (unsigned long)4.5e9);
  printf("%u\n", (unsigned)3.99f);
  return 0;
}
