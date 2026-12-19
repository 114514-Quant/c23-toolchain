// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: any
// 6.3.1.3: long long conversions
#include <stdio.h>
int main(void) {
  long long ll = -1;
  printf("%llu\n", (unsigned long long)ll);
  printf("%lld\n", (long long)4294967296u);
  printf("%lld\n", (long long)4294967297u);
  printf("%lld\n", (long long)2147483648u);
  return 0;
}
