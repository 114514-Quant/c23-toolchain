// FEATURES: lang.lex.digit-sep
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 1'000'000, 1'2'3'4, 1'0);
  printf("%d %d %d\n", 0x1'F, 0b1'0'1, 01'2);
  printf("%lld\n", 1'000'000'000'000'000'000LL);
  return 0;
}
