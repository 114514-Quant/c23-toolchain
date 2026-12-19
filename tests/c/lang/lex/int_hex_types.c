// FEATURES: lang.lex.int-hex lang.lex.int-type
// ORACLE: any
#include <stdio.h>
#define T(x) _Generic((x), int: 1, unsigned int: 2, long: 3, unsigned long: 4, long long: 5, unsigned long long: 6, default: 0)
int main(void) {
  printf("%d %d %d\n", T(0x80000000), T(0xFFFFFFFF), T(0x100000000));
  printf("%d %d %d\n", T(0x7FFFFFFFFFFFFFFF), T(0x8000000000000000), T(0xFFFFFFFFFFFFFFFF));
  printf("%d %d\n", T(0xFFFFFFFFFFFFFFFFu), T(0x7FFFFFFF));
  return 0;
}
