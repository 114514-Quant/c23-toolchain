// FEATURES: lang.lex.int-suffix
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%u %ld\n", 4000000000u, 10000000000l);
  printf("%llu %llu\n", 18446744073709551615ull, 0xFFull);
  printf("%d %ld\n", 0777L, 0x7FFFFFFFl);
  return 0;
}
