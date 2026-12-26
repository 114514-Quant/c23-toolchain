// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: any
// 6.3.1.3: unsigned to wider unsigned: zero extension
#include <stdio.h>
int main(void) {
  unsigned u = 4294967295u;
  printf("%lu\n", (unsigned long)u);
  printf("%lu\n", (unsigned long)-1);
  printf("%llu\n", (unsigned long long)-1);
  printf("%lu\n", (unsigned long)2147483648u);
  return 0;
}
